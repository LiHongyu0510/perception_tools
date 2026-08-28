#!/usr/bin/env python3
"""
Pure Python lidar point cloud decoder (no ROS dependency).

Supports:
  - RoboSense (速腾) HELIOS MSOP/DIFOP binary packets
  - Livox MID-360 custom binary format (0xDDBB / 0xCCAA)
  - Hesai (禾赛) / Airy storage-packet format (0xDDBB header, uint32 points_num)
  - Vanjee storage-packet format (0xDDCC header, 12-byte points)

Output: per-frame .bin, .pcd, or .txt files.

Usage:
    python lidar_decode.py <input_dir> [output_dir] [bin|pcd|txt] [bev_mode]
"""

import sys
import re
import struct
import math
import time
import os
import argparse
from pathlib import Path
from concurrent.futures import ProcessPoolExecutor, as_completed
from collections import defaultdict
from typing import Tuple, List, Dict, Optional

# ---------------------------------------------------------------------------
# Constants
# ---------------------------------------------------------------------------
DEGREE_TO_RADIAN = math.pi / 180.0

# ---------------------------------------------------------------------------
# Pre-compiled struct formats for hot-path unpacking
# ---------------------------------------------------------------------------
_STRUCT_Bh = struct.Struct(">Bh")
_STRUCT_H = struct.Struct(">H")
_STRUCT_HB = struct.Struct(">HB")
_STRUCT_4f = struct.Struct("4f")
_STRUCT_4fd = struct.Struct("4fd")
_STRUCT_H_LE = struct.Struct("<H")
_STRUCT_QH = struct.Struct("<QH")
_STRUCT_QI = struct.Struct("<QI")
_STRUCT_POINT_10 = struct.Struct("<hhhBBH")    # XYZITO: 10 bytes (0xDDBB)
_STRUCT_POINT_8 = struct.Struct("<hhhBB")       # XYZIT: 8 bytes (0xCCAA)
_STRUCT_POINT_12 = struct.Struct("<hhhBBHH")    # XYZITO + pad: 12 bytes (0xDDCC Vanjee)

# ---------------------------------------------------------------------------
# Trigon: pre-computed sine/cosine lookup table (mirrors C++ Trigon class)
# ---------------------------------------------------------------------------
class Trigon:
    """Pre-computed sine/cosine lookup for integer 0.01-degree angles."""

    ANGLE_MIN = -9000
    ANGLE_MAX = 45000

    def __init__(self):
        n = self.ANGLE_MAX - self.ANGLE_MIN
        self._sins = [0.0] * n
        self._coss = [0.0] * n
        for i in range(self.ANGLE_MIN, self.ANGLE_MAX):
            rad = (i * 0.01) * DEGREE_TO_RADIAN
            idx = i - self.ANGLE_MIN
            self._sins[idx] = math.sin(rad)
            self._coss[idx] = math.cos(rad)

    def sin(self, angle: int) -> float:
        if angle < self.ANGLE_MIN or angle >= self.ANGLE_MAX:
            angle = 0
        return self._sins[angle - self.ANGLE_MIN]

    def cos(self, angle: int) -> float:
        if angle < self.ANGLE_MIN or angle >= self.ANGLE_MAX:
            angle = 0
        return self._coss[angle - self.ANGLE_MIN]


# ---------------------------------------------------------------------------
# SplitStrategyByAngle (mirrors C++ class)
# ---------------------------------------------------------------------------
class SplitStrategyByAngle:
    """Determines when to split a new point cloud frame based on azimuth crossing."""

    def __init__(self, split_angle: int):
        self._split_angle = split_angle
        self._prev_angle = split_angle

    def new_block(self, angle: int) -> bool:
        if angle < self._prev_angle:
            self._prev_angle -= 36000
        result = (self._prev_angle < self._split_angle) and (self._split_angle <= angle)
        self._prev_angle = angle
        return result


# ---------------------------------------------------------------------------
# BlockIterator (mirrors C++ class)
# ---------------------------------------------------------------------------
class BlockIterator:
    """Pre-computes azimuth diffs and timestamps for each block in an MSOP packet."""

    MAX_BLOCKS_PER_PKT = 12

    def __init__(self, azimuths: List[int], blocks_per_pkt: int,
                 block_duration: float, block_az_duration: int,
                 fov_blind_duration: float):
        self._az_diffs = [0] * self.MAX_BLOCKS_PER_PKT
        self._tss = [0.0] * self.MAX_BLOCKS_PER_PKT

        tss = 0.0
        for blk in range(blocks_per_pkt - 1):
            ts_diff = block_duration
            az_diff = azimuths[blk + 1] - azimuths[blk]
            if az_diff < 0:
                az_diff += 36000
            if az_diff > 100:
                az_diff = block_az_duration
                ts_diff = fov_blind_duration
            self._az_diffs[blk] = az_diff
            self._tss[blk] = tss
            tss += ts_diff

        self._az_diffs[blocks_per_pkt - 1] = block_az_duration

    def get(self, blk: int):
        return self._az_diffs[blk], self._tss[blk]


# ---------------------------------------------------------------------------
# RoboSense HELIOS packet structures
# ---------------------------------------------------------------------------
MSOP_HEADER_SIZE = 42
MSOP_BLOCK_SIZE = 100
MSOP_PKT_SIZE = 1248

DIFOP_VERT_ANGLE_OFFSET = 468
DIFOP_HORIZ_ANGLE_OFFSET = 564
DIFOP_PKT_SIZE = 1248


# ---------------------------------------------------------------------------
# RoboSense Decoder
# ---------------------------------------------------------------------------
class RslidarDecode:
    """Decode RoboSense HELIOS MSOP/DIFOP binary data to point clouds."""

    FIRING_TSS = [
        0.00,  1.57,  3.15,  4.72,  6.30,  7.87,  9.45, 11.36,
        13.26, 15.17, 17.08, 18.99, 20.56, 22.14, 23.71, 25.29,
        26.53, 29.01, 27.77, 30.25, 31.49, 33.98, 32.73, 35.22,
        36.46, 37.70, 38.94, 40.18, 41.42, 42.67, 43.91, 45.15,
    ]

    BLK_TS_US = 55.56
    BLOCK_DURATION = BLK_TS_US / 1_000_000.0
    BLOCK_AZ_DURATION = 20
    FOV_BLIND_DURATION = 0.0
    BLOCKS_PER_PKT = 12
    CHANNELS_PER_BLOCK = 32

    def __init__(self, msop_file: str, difop_file: str,
                 input_dir: Path, save_path: Path,
                 output_fmt: str, mode: str):
        self._mode = mode
        self._save_pcd = (output_fmt == "pcd")
        self._save_txt = (output_fmt == "txt")
        self._pkt_count = 0
        self._first_pts_time_ms = -1.0
        self._first_run_flag = False
        self._first_packet = False
        self._point_num = 0

        if save_path is not None and str(save_path) != "":
            out_dir = save_path
        else:
            out_dir = input_dir.parent.parent

        out_dir.mkdir(parents=True, exist_ok=True)

        self._name = Path(msop_file).parent.name

        msop_filename = Path(msop_file).name
        msop_time = msop_filename[11:24]

        fmt_dir = output_fmt if output_fmt != "bin" else "bin"
        if mode == "bev_mode":
            self._out_dir = out_dir / fmt_dir / self._name / msop_time
        else:
            self._out_dir = out_dir / fmt_dir / self._name
        self._out_dir.mkdir(parents=True, exist_ok=True)

        # Parse DIFOP calibration
        with open(difop_file, "rb") as f:
            difop_data = f.read(DIFOP_PKT_SIZE)

        self._vert_angles = [0.0] * 32
        self._horiz_angles = [0.0] * 32
        self._parse_angle_calibration(difop_data)

        self._chan_azis = [t / self.BLK_TS_US for t in self.FIRING_TSS]
        self._chan_tss = [t / 1_000_000.0 for t in self.FIRING_TSS]

        self._trigon = Trigon()

        # Read entire MSOP file into memory (single I/O, parse from RAM)
        with open(msop_file, "rb") as f:
            self._data = f.read()

    def _sin(self, angle: int) -> float:
        return self._trigon.sin(angle)

    def _cos(self, angle: int) -> float:
        return self._trigon.cos(angle)

    def _parse_angle_calibration(self, difop_data: bytes):
        for i in range(32):
            offset = DIFOP_VERT_ANGLE_OFFSET + i * 3
            sign, value = _STRUCT_Bh.unpack_from(difop_data, offset)
            self._vert_angles[i] = float(-value if sign != 0 else value)
        for i in range(32):
            offset = DIFOP_HORIZ_ANGLE_OFFSET + i * 3
            sign, value = _STRUCT_Bh.unpack_from(difop_data, offset)
            self._horiz_angles[i] = float(-value if sign != 0 else value)

    @staticmethod
    def _get_timestamp(ts_data: bytes) -> int:
        sec = int.from_bytes(ts_data[0:6], "big")
        us = int.from_bytes(ts_data[6:10], "big")
        return sec * 1_000_000 + us

    @staticmethod
    def _distance_section(distance: float) -> bool:
        return 0.2 <= distance <= 200.0

    @staticmethod
    def _azimuth_section(angle: int) -> bool:
        return True

    def _save_frame(self, items, frame_idx: int):
        """Save frame in the current output format.
        For txt/pcd: items is a list of pre-formatted strings.
        For bin: items is a list of tuples (x, y, z, intensity) or (x, y, z, intensity, ts)."""
        if self._point_num != 57600:
            self._pkt_count = 0
            self._point_num = 0
            self._first_packet = True
            self._first_run_flag = False
            return

        stamp_ms = int(self._first_pts_time_ms)
        if self._save_pcd:
            filename = self._out_dir / f"{frame_idx}_{stamp_ms}.pcd"
            with open(filename, "w") as f:
                n = len(items)
                if self._mode == "bev_mode":
                    f.write(f"# .PCD v0.7 - Point Cloud Data file format\n"
                            f"VERSION 0.7\n"
                            f"FIELDS x y z intensity timestamp\n"
                            f"SIZE 4 4 4 4 8\n"
                            f"TYPE F F F F F\n"
                            f"COUNT 1 1 1 1 1\n"
                            f"WIDTH {n}\n"
                            f"HEIGHT 1\n"
                            f"VIEWPOINT 0 0 0 1 0 0 0\n"
                            f"POINTS {n}\n"
                            f"DATA ascii\n")
                else:
                    f.write(f"# .PCD v0.7 - Point Cloud Data file format\n"
                            f"VERSION 0.7\n"
                            f"FIELDS x y z intensity\n"
                            f"SIZE 4 4 4 4\n"
                            f"TYPE F F F F\n"
                            f"COUNT 1 1 1 1\n"
                            f"WIDTH {n}\n"
                            f"HEIGHT 1\n"
                            f"VIEWPOINT 0 0 0 1 0 0 0\n"
                            f"POINTS {n}\n"
                            f"DATA ascii\n")
                f.write('\n'.join(items))
                f.write('\n')
        elif self._save_txt:
            filename = self._out_dir / f"{frame_idx}_{stamp_ms}.txt"
            with open(filename, "w") as f:
                f.write('\n'.join(items))
                f.write('\n')
        else:
            filename = self._out_dir / f"{frame_idx}_{stamp_ms}.bin"
            with open(filename, "wb") as f:
                if self._mode == "bev_mode":
                    for p in items:
                        f.write(_STRUCT_4fd.pack(p[0], p[1], p[2], p[3], p[4]))
                else:
                    for p in items:
                        f.write(_STRUCT_4f.pack(p[0], p[1], p[2], p[3]))

        self._pkt_count = 0
        self._point_num = 0
        self._first_packet = True
        self._first_run_flag = False

    def parse_and_save(self):
        """Main decode loop - parses from in-memory buffer."""
        data = self._data
        data_len = len(data)
        split_strategy = SplitStrategyByAngle(0)
        frame_counter = 0
        expected_id = b'\xff\xee'

        items = []
        is_text = self._save_txt or self._save_pcd
        is_bev = (self._mode == "bev_mode")

        # Pre-fetch local references for hot loop
        trigon = self._trigon
        chan_azis = self._chan_azis
        chan_tss = self._chan_tss
        vert_angles = self._vert_angles
        horiz_angles = self._horiz_angles
        pkt_size = MSOP_PKT_SIZE
        hdr_size = MSOP_HEADER_SIZE
        blk_size = MSOP_BLOCK_SIZE

        off = 0
        while off + pkt_size <= data_len:
            pkt_data = data[off:off + pkt_size]
            off += pkt_size

            if not self._first_run_flag:
                self._pkt_count += 1

            # Parse header timestamp (offset 20, 10 bytes)
            pkt_ts = self._get_timestamp(pkt_data[20:30]) * 1e-6

            # Parse all 12 block azimuths
            azimuths = []
            for blk_i in range(12):
                az_raw = _STRUCT_H.unpack_from(pkt_data, hdr_size + blk_i * blk_size + 2)[0]
                azimuths.append(az_raw)

            block_iter = BlockIterator(azimuths, self.BLOCKS_PER_PKT,
                                       self.BLOCK_DURATION,
                                       self.BLOCK_AZ_DURATION,
                                       self.FOV_BLIND_DURATION)

            for blk_i in range(12):
                blk_offset = hdr_size + blk_i * blk_size

                if pkt_data[blk_offset:blk_offset + 2] != expected_id:
                    print("[rslidar] block id error")
                    break

                azimuth_raw = azimuths[blk_i]
                azimuth_int = int(azimuth_raw / 100.0)
                az_diff, block_ts_off = block_iter.get(blk_i)

                if azimuth_int == 0:
                    self._first_run_flag = True

                if not self._first_run_flag:
                    continue

                if self._first_packet:
                    self._first_packet = False

                block_ts = pkt_ts + block_ts_off

                # Check frame split
                if split_strategy.new_block(azimuth_raw):
                    self._save_frame(items, frame_counter)
                    items.clear()
                    frame_counter += 1
                    self._first_pts_time_ms = -1.0

                # Process 32 channels
                for chan in range(32):
                    chan_offset = blk_offset + 4 + chan * 3
                    distance_raw, intensity = _STRUCT_HB.unpack_from(pkt_data, chan_offset)

                    distance = distance_raw * 0.0025
                    angle_horiz = azimuth_raw + int(az_diff * chan_azis[chan])
                    angle_vert = vert_angles[chan]
                    angle_horiz_final = angle_horiz + horiz_angles[chan]
                    point_timestamp = block_ts + chan_tss[chan]

                    self._point_num += 1

                    if not self._distance_section(distance):
                        continue

                    angle_vert_i = int(angle_vert)
                    angle_horiz_final_i = int(angle_horiz_final)
                    angle_horiz_i = int(angle_horiz)

                    cos_vert = trigon.cos(angle_vert_i)
                    sin_vert = trigon.sin(angle_vert_i)
                    cos_horiz_final = trigon.cos(angle_horiz_final_i)
                    sin_horiz_final = trigon.sin(angle_horiz_final_i)
                    cos_horiz = trigon.cos(angle_horiz_i)
                    sin_horiz = trigon.sin(angle_horiz_i)

                    x = (distance * cos_vert * cos_horiz_final +
                         0.03498 * cos_horiz)
                    y = (-distance * cos_vert * sin_horiz_final -
                         0.03498 * sin_horiz)
                    z = distance * sin_vert
                    intensity_f = float(intensity)

                    # Filter: remove points too close or in rear-blind zone
                    dist2 = x * x + y * y + z * z
                    if dist2 < 0.49:  # 0.7^2 = 0.49, skip sqrt for early reject
                        continue
                    distance_filter = math.sqrt(dist2)
                    if distance_filter <= 3.5:
                        azimuth_filter = math.atan2(y, x) * 57.2958
                        pitch = math.atan2(z, math.sqrt(x * x + y * y)) * 57.2958
                        if ((145.0 <= azimuth_filter <= 180.0 and -90.0 <= pitch <= -0.1) or
                            (-180.0 <= azimuth_filter <= -145.0 and -90.0 <= pitch <= -0.1)):
                            continue

                    if self._first_pts_time_ms == -1.0:
                        self._first_pts_time_ms = point_timestamp * 1000.0

                    ts_ms = point_timestamp * 1000.0
                    if is_text:
                        if is_bev:
                            items.append(
                                f"{x:.6f} {y:.6f} {z:.6f} {intensity_f:.6f} {ts_ms:.6f}")
                        else:
                            items.append(
                                f"{x:.6f} {y:.6f} {z:.6f} {intensity_f:.6f}")
                    else:
                        if is_bev:
                            items.append((x, y, z, intensity_f, ts_ms))
                        else:
                            items.append((x, y, z, intensity_f))

        # Save last frame
        if items:
            self._save_frame(items, frame_counter)


# ---------------------------------------------------------------------------
# Livox / Hesai Decoder
# ---------------------------------------------------------------------------
class LivoxlidarDecode:
    """Decode storage-packet point cloud data (Livox / Hesai / Airy / Vanjee)."""

    def __init__(self, filename: str, input_dir: Path, save_path: Path,
                 output_fmt: str, mode: str):
        self._mode = mode
        self._save_pcd = (output_fmt == "pcd")
        self._save_txt = (output_fmt == "txt")

        if save_path is not None and str(save_path) != "":
            out_dir = save_path
        else:
            out_dir = input_dir.parent

        out_dir.mkdir(parents=True, exist_ok=True)

        self._name = Path(filename).parent.name

        output_name = self._name
        for suffix in ("_airy", "_vanjee"):
            pos = output_name.find(suffix)
            if pos != -1:
                output_name = output_name[:pos] + output_name[pos + len(suffix):]
                break

        basename = Path(filename).name
        package_time = basename[7:20]

        fmt_dir = output_fmt if output_fmt != "bin" else "bin"
        if mode == "bev_mode":
            self._out_dir = out_dir / fmt_dir / output_name / package_time
        else:
            self._out_dir = out_dir / fmt_dir / output_name
        self._out_dir.mkdir(parents=True, exist_ok=True)

        # Read entire input file into memory
        with open(filename, "rb") as f:
            self._data = f.read()

        self._frame_counter = 0

        name_lower = self._name.lower()
        # Vanjee/Airy/Hesai use uint64 timestamp + uint32 points_num header.
        self._is_storage_packet_v1 = ("hesai" in name_lower or
                                      "airy" in name_lower or
                                      "vanjee" in name_lower)

    def parse_and_save(self):
        """Main decode loop - parses packets from in-memory buffer."""
        data = self._data
        data_len = len(data)
        off = 0
        is_text = self._save_txt or self._save_pcd
        is_pcd = self._save_pcd

        while off + 4 <= data_len:  # minimum: 2 (id) + 2 (points_num minimum header)
            # Read data_id (uint16 LE)
            data_id = _STRUCT_H_LE.unpack_from(data, off)[0]
            off += 2

            if self._is_storage_packet_v1:
                if off + 12 > data_len:
                    break
                timestamp, points_num = _STRUCT_QI.unpack_from(data, off)
                off += 12
            else:
                if off + 10 > data_len:
                    break
                timestamp, points_num = _STRUCT_QH.unpack_from(data, off)
                off += 10

            if points_num == 0:
                continue

            if data_id == 0xDDBB:
                point_size = 10
            elif data_id == 0xDDCC:
                point_size = 12
            elif data_id == 0xCCAA:
                point_size = 8
            else:
                sys.stderr.write(
                    f"[livox] unsupported data_id: 0x{data_id:04X} at offset {off - (14 if self._is_storage_packet_v1 else 12)}, stop\n")
                break

            bulk_size = points_num * point_size
            if off + bulk_size > data_len:
                break

            # Build output directly - no intermediate tuple list
            if is_text:
                lines = self._parse_points_to_lines(data, off, points_num,
                                                    data_id, timestamp, is_pcd)
            else:
                lines = self._parse_points_to_tuples(data, off, points_num,
                                                     data_id, timestamp)

            off += bulk_size

            if not lines:
                continue

            # Write frame output
            stamp_sec = timestamp // 1_000_000
            if is_text:
                ext = "pcd" if is_pcd else "txt"
                filename = self._out_dir / f"{self._frame_counter}_{stamp_sec}.{ext}"
                with open(filename, "w") as f:
                    if is_pcd:
                        n = len(lines)
                        f.write(f"# .PCD v0.7 - Point Cloud Data file format\n"
                                f"VERSION 0.7\n"
                                f"FIELDS x y z intensity tag line timestamp\n"
                                f"SIZE 4 4 4 4 1 1 8\n"
                                f"TYPE F F F F U U F\n"
                                f"COUNT 1 1 1 1 1 1 1\n"
                                f"WIDTH {n}\n"
                                f"HEIGHT 1\n"
                                f"VIEWPOINT 0 0 0 1 0 0 0\n"
                                f"POINTS {n}\n"
                                f"DATA ascii\n")
                    f.write('\n'.join(lines))
                    f.write('\n')
            else:
                filename = self._out_dir / f"{self._frame_counter}_{stamp_sec}.bin"
                with open(filename, "wb") as f:
                    for p in lines:
                        f.write(_STRUCT_4f.pack(p[0], p[1], p[2], p[3]))

            self._frame_counter += 1

    @staticmethod
    def _parse_points_to_lines(data: bytes, off: int, points_num: int,
                                data_id: int, timestamp: int,
                                is_pcd: bool) -> List[str]:
        """Parse points from memory buffer directly into formatted strings."""
        lines = []
        last_ts_us = timestamp // 1000

        if data_id == 0xDDBB:  # XYZITO: 10 bytes per point
            fmt = "{:.6f}" if is_pcd else "{}"
            for i in range(points_num):
                poff = off + i * 10
                px, py, pz, intensity, tag, offset_ts = _STRUCT_POINT_10.unpack_from(data, poff)
                curr_ts_us = last_ts_us + offset_ts
                if is_pcd:
                    lines.append(
                        f"{px/100.0:.6f} {py/100.0:.6f} {pz/100.0:.6f} "
                        f"{float(intensity):.6f} {tag} 1 {curr_ts_us/1000.0:.6f}")
                else:
                    lines.append(
                        f"{px/100.0} {py/100.0} {pz/100.0} {float(intensity)} {tag} 1 {curr_ts_us/1000.0}")
                last_ts_us = curr_ts_us
        elif data_id == 0xDDCC:  # Vanjee XYZITO+pad: 12 bytes per point
            for i in range(points_num):
                poff = off + i * 12
                px, py, pz, intensity, tag, offset_ts, _pad = _STRUCT_POINT_12.unpack_from(data, poff)
                curr_ts_us = last_ts_us + offset_ts
                if is_pcd:
                    lines.append(
                        f"{px/100.0:.6f} {py/100.0:.6f} {pz/100.0:.6f} "
                        f"{float(intensity):.6f} {tag} 1 {curr_ts_us/1000.0:.6f}")
                else:
                    lines.append(
                        f"{px/100.0} {py/100.0} {pz/100.0} {float(intensity)} {tag} 1 {curr_ts_us/1000.0}")
                last_ts_us = curr_ts_us
        elif data_id == 0xCCAA:  # XYZIT: 8 bytes per point
            for i in range(points_num):
                poff = off + i * 8
                px, py, pz, intensity, tag = _STRUCT_POINT_8.unpack_from(data, poff)
                if is_pcd:
                    lines.append(
                        f"{px/100.0:.6f} {py/100.0:.6f} {pz/100.0:.6f} "
                        f"{float(intensity):.6f} {tag} 1 0.000000")
                else:
                    lines.append(
                        f"{px/100.0} {py/100.0} {pz/100.0} {float(intensity)} {tag} 1 0.0")
        else:
            sys.stderr.write(f"[livox] invalid data_id: 0x{data_id:04X}\n")

        return lines

    @staticmethod
    def _parse_points_to_tuples(data: bytes, off: int, points_num: int,
                                 data_id: int, timestamp: int) -> List[Tuple]:
        """Parse points from memory buffer into tuples (for bin output)."""
        points = []
        last_ts_us = timestamp // 1000

        if data_id == 0xDDBB:
            for i in range(points_num):
                poff = off + i * 10
                px, py, pz, intensity, tag, offset_ts = _STRUCT_POINT_10.unpack_from(data, poff)
                curr_ts_us = last_ts_us + offset_ts
                points.append((
                    px / 100.0, py / 100.0, pz / 100.0,
                    float(intensity), tag, 1, curr_ts_us / 1000.0))
                last_ts_us = curr_ts_us
        elif data_id == 0xDDCC:
            for i in range(points_num):
                poff = off + i * 12
                px, py, pz, intensity, tag, offset_ts, _pad = _STRUCT_POINT_12.unpack_from(data, poff)
                curr_ts_us = last_ts_us + offset_ts
                points.append((
                    px / 100.0, py / 100.0, pz / 100.0,
                    float(intensity), tag, 1, curr_ts_us / 1000.0))
                last_ts_us = curr_ts_us
        elif data_id == 0xCCAA:
            for i in range(points_num):
                poff = off + i * 8
                px, py, pz, intensity, tag = _STRUCT_POINT_8.unpack_from(data, poff)
                points.append((
                    px / 100.0, py / 100.0, pz / 100.0,
                    float(intensity), tag, 1, 0.0))
        else:
            sys.stderr.write(f"[livox] invalid data_id: 0x{data_id:04X}\n")

        return points


# ---------------------------------------------------------------------------
# File classification
# ---------------------------------------------------------------------------
def classify_files(directory: Path):
    """Classify input files into RoboSense and storage-packet categories."""
    msop_pattern = re.compile(r"lidarMSOP(\d+)_(\d{6,8}_\d{6})")
    difop_pattern = re.compile(r"lidarDIFOP(\d+)_(\d{6,8}_\d{6})")
    # lidar0_YYYYMMDD_HHMMSS — Livox / Airy / Vanjee storage packets
    storage_packet_pattern = re.compile(r"^lidar([0-3])_\d{8}_\d{6}$")

    rslidar_files = defaultdict(list)
    livox_files = defaultdict(list)

    _skip_dirs = {"bin", "txt", "pcd"}

    all_files = []
    for item in directory.iterdir():
        if item.is_dir() and item.name in _skip_dirs:
            continue
        if item.is_dir():
            all_files.extend(p for p in item.rglob("*") if p.is_file())
        elif item.is_file():
            all_files.append(item)

    all_files.sort(key=lambda p: p.name)

    for file_path in all_files:
        filename = file_path.name

        m = storage_packet_pattern.match(filename)
        if m:
            key = "lidar" + m.group(1)
            livox_files[key].append(str(file_path))
            continue

        m = msop_pattern.search(filename)
        if m:
            key = m.group(1) + "_" + m.group(2)
            rslidar_files[key].append((str(file_path), ""))
            continue

        m = difop_pattern.search(filename)
        if m:
            key = m.group(1) + "_" + m.group(2)
            rslidar_files[key].append(("", str(file_path)))
            continue

    return dict(rslidar_files), dict(livox_files)


# ---------------------------------------------------------------------------
# Processing entry points
# ---------------------------------------------------------------------------
def _rslidar_tasks(rslidar_files: Dict) -> List[Tuple[str, str, str]]:
    """Build independent RoboSense decode tasks: (key, msop_file, difop_file)."""
    tasks = []
    for key, files in rslidar_files.items():
        msop_file = ""
        difop_file = ""
        for msop, difop in files:
            if msop:
                msop_file = msop
            if difop:
                difop_file = difop

        if not msop_file or not difop_file:
            print(f"[rslidar] skipping {key}: missing MSOP or DIFOP")
            continue

        tasks.append((key, msop_file, difop_file))
    return tasks


def _input_file_size(task: Tuple) -> int:
    kind = task[0]
    if kind == "rslidar":
        return Path(task[2]).stat().st_size
    return Path(task[2]).stat().st_size


def _available_memory_bytes() -> Optional[int]:
    meminfo = Path("/proc/meminfo")
    if not meminfo.exists():
        return None

    for line in meminfo.read_text().splitlines():
        if line.startswith("MemAvailable:"):
            parts = line.split()
            if len(parts) >= 2:
                return int(parts[1]) * 1024
    return None


def _choose_worker_count(requested_workers: Optional[int],
                         tasks: List[Tuple]) -> int:
    if not tasks:
        return 1

    if requested_workers is not None:
        return max(1, min(requested_workers, len(tasks)))

    cpu_count = os.cpu_count() or 1
    cpu_limit = max(1, min(len(tasks), max(1, cpu_count - 1), 8))

    available_mem = _available_memory_bytes()
    if available_mem is None:
        return cpu_limit

    largest_input = max((_input_file_size(task) for task in tasks), default=0)
    if largest_input <= 0:
        return cpu_limit

    # Each worker reads one whole input file and can temporarily hold decoded
    # frame data before writing. Keep a reserve for the OS and other processes.
    mem_per_worker = max(largest_input * 3, 512 * 1024 * 1024)
    mem_limit = max(1, int((available_mem * 0.70) // mem_per_worker))
    return max(1, min(cpu_limit, mem_limit))


def process_rslidar_one(key: str, msop_file: str, difop_file: str,
                        input_dir: Path, save_path: Path,
                        output_fmt: str, mode: str) -> str:
    """Process one RoboSense MSOP/DIFOP pair."""
    decoder = RslidarDecode(msop_file, difop_file, input_dir,
                            save_path, output_fmt, mode)
    decoder.parse_and_save()
    return f"RSLiDAR {key}"


def process_livox_file(key: str, livox_file: str, input_dir: Path,
                       save_path: Path, output_fmt: str, mode: str) -> str:
    """Process one Livox/Hesai input file."""
    path = Path(livox_file)
    if not path.exists():
        raise FileNotFoundError(livox_file)
    if path.stat().st_size == 0:
        return f"{key} skipped empty file {livox_file}"

    decoder = LivoxlidarDecode(livox_file, input_dir, save_path,
                               output_fmt, mode)
    decoder.parse_and_save()
    return f"{key} {livox_file}"


# ---------------------------------------------------------------------------
# Main
# ---------------------------------------------------------------------------
def main():
    parser = argparse.ArgumentParser(
        description="Pure Python lidar point cloud decoder (RoboSense + Livox/Hesai/Airy/Vanjee)")
    parser.add_argument("input_dir", help="Directory containing lidar data files")
    parser.add_argument("output_dir", nargs="?", default="",
                        help="Directory to save output files")
    parser.add_argument("format", nargs="?", choices=["bin", "pcd", "txt"], default="bin",
                        help="Output format: bin, pcd, or txt (default: bin)")
    parser.add_argument("mode", nargs="?", choices=["bev_mode", ""], default="",
                        help="Decode mode: bev_mode or empty for normal")
    parser.add_argument("-j", "--workers", type=int, default=None,
                        help="Number of parallel worker processes (default: auto)")
    args = parser.parse_args()

    input_dir = Path(args.input_dir)
    if not input_dir.is_dir():
        print(f"Error: {input_dir} is not a directory")
        sys.exit(1)

    save_path = Path(args.output_dir) if args.output_dir else None
    output_fmt = args.format
    mode = args.mode

    print("Classifying lidar files...")
    rslidar_files, livox_files = classify_files(input_dir)

    rslidar_tasks = _rslidar_tasks(rslidar_files)
    tasks = []

    for key, msop_file, difop_file in rslidar_tasks:
        tasks.append(("rslidar", key, msop_file, difop_file))

    for key, files in livox_files.items():
        for livox_file in files:
            tasks.append(("livox", key, livox_file))

    print(f"Found {len(rslidar_tasks)} RoboSense file pairs")
    print(f"Found {sum(len(v) for v in livox_files.values())} storage-packet files "
          f"(Livox/Hesai/Airy/Vanjee)")

    if not tasks:
        print("No lidar files found.")
        return

    start_time = time.time()
    workers = _choose_worker_count(args.workers, tasks)

    print(f"Using {workers} worker process(es)")

    with ProcessPoolExecutor(max_workers=workers) as executor:
        futures = []

        for task in tasks:
            if task[0] == "rslidar":
                _, key, msop_file, difop_file = task
                print(f"submit rslidar_key: {key}, msop: {msop_file}, difop: {difop_file}")
                futures.append(executor.submit(
                    process_rslidar_one, key, msop_file, difop_file,
                    input_dir, save_path, output_fmt, mode))
            else:
                _, key, livox_file = task
                print(f"submit {key}: {livox_file}")
                futures.append(executor.submit(
                    process_livox_file, key, livox_file, input_dir, save_path,
                    output_fmt, mode))

        for future in as_completed(futures):
            try:
                result = future.result()
                print(f"finished: {result}")
            except Exception as e:
                print(f"Worker error: {e}")

    elapsed = time.time() - start_time
    print(f"Done! Elapsed: {elapsed:.1f}s")


if __name__ == "__main__":
    main()
