#!/usr/bin/env python3
"""
Pure Python H264 video decoder (no ROS dependency).

Reads raw binary video log files (originally .db3 rosbag2 records but now stored as raw
serialized data), extracts H264 bitstreams, and decodes them to JPEG images.

Usage:
    python3 h265_decode_perception.py <video_folder> <output_folder> [mode]

The video folder contains subdirectories (center_front, surrounding_back, etc.),
each containing raw binary files with H264 video data.
"""

import os
import sys
import struct
import logging
import threading
import re
import cv2
from pathlib import Path


# ---------------------------------------------------------------------------
# Protobuf / binary file parsing
# ---------------------------------------------------------------------------

def _decode_varint(data: bytes, offset: int):
    """Decode a protobuf varint starting at *offset*.  Returns (value, new_offset)."""
    value = 0
    shift = 0
    while offset < len(data):
        byte = data[offset]
        value |= (byte & 0x7F) << shift
        offset += 1
        if (byte & 0x80) == 0:
            break
        shift += 7
    return value, offset


def _parse_message_metadata(data: bytes, h2642_pos: int):
    """
    Parse frame_id and timestamp from the protobuf header that ends at h2642_pos.

    The protobuf header before the "h2642" marker contains:
      field 1: string frame_id
      field 2: sub-message with timestamp (tagged 12 0c)
        field 1: varint seconds
        field 2: varint nanoseconds

    Returns (frame_id, timestamp_ms) or (None, None) on parse failure.
    """
    # The image metadata sub-message appears immediately before field 5
    # ("h2642"). Its field 1 is frame_id, but observed logs use different
    # frame_id lengths, e.g. "1201" instead of the old hard-coded 5 digits.
    header_start = max(0, h2642_pos - 80)
    tag_pos = -1
    frame_id = None

    for j in range(h2642_pos - 2, header_start - 1, -1):
        if data[j] != 0x0a:
            continue
        frame_len = data[j + 1]
        frame_start = j + 2
        frame_end = frame_start + frame_len
        if frame_len == 0 or frame_len > 32 or frame_end > h2642_pos:
            continue

        frame_id_bytes = data[frame_start:frame_end]
        if not all(48 <= b <= 57 for b in frame_id_bytes):
            continue

        # Field 2 should be the timestamp sub-message after frame_id.
        if frame_end + 2 <= h2642_pos and data[frame_end] == 0x12:
            tag_pos = j
            frame_id = frame_id_bytes.decode('ascii')
            break

    if tag_pos == -1 or frame_id is None:
        return None, None

    # Find the timestamp sub-message: 12 XX (field 2, length-delimited)
    # Look for the byte 0x12 (field 2 tag) followed by any reasonable length.
    ts_pos = -1
    ts_len = 12  # default
    for j in range(tag_pos + 2, h2642_pos):
        if data[j] == 0x12 and j + 1 < h2642_pos:
            candidate_len = data[j + 1]
            if 8 <= candidate_len <= 14:  # reasonable timestamp message size
                ts_pos = j
                ts_len = candidate_len
                break

    if ts_pos == -1:
        return None, None

    ts_data_start = ts_pos + 2
    ts_data_end = ts_data_start + ts_len

    if ts_data_end > len(data):
        return None, None

    # Decode the two varints inside the timestamp sub-message
    off = ts_data_start
    if off < ts_data_end and data[off] & 0x07 == 0:  # field 1, varint
        off += 1  # skip tag byte (08)
        sec, off = _decode_varint(data, off)
    else:
        return None, None

    if off < ts_data_end and data[off] & 0x07 == 0:  # field 2, varint
        off += 1  # skip tag byte (10)
        nanosec, off = _decode_varint(data, off)
    else:
        return None, None

    timestamp_ms = sec * 1000 + nanosec // 1_000_000
    return frame_id, timestamp_ms


def _find_message_boundaries(data: bytes) -> list:
    """
    Find all protobuf message boundaries in the raw binary data.

    Each message consists of:
      [protobuf header (~30-32 bytes)] [00 00 00 01] [H264 NAL unit(s)]

    Returns a list of (header_start, nal_start, frame_id, timestamp_ms) tuples.
    """
    boundaries = []
    idx = 0
    marker = b'h2642'

    while True:
        marker_pos = data.find(marker, idx)
        if marker_pos == -1:
            break

        after_marker = marker_pos + 5  # past 'h2642'
        if after_marker + 6 > len(data):
            idx = marker_pos + 5
            continue

        # The bytes between "h2642" and the Annex-B start code encode the
        # payload length as a protobuf varint, so the start code can appear at
        # different offsets (observed offsets: 2 and 3 bytes).
        nal_pos = data.find(b'\x00\x00\x00\x01', after_marker, after_marker + 12)
        if nal_pos != -1:

            # Find the outermost message boundary by looking for the
            # field-1 length-delimited tag (0x0a) followed by a sensible
            # length byte (0x05, 0x14, or 0x15) in the bytes before "h2642".
            hdr_start = marker_pos
            search_end = max(0, marker_pos - 55)
            for j in range(marker_pos - 1, search_end, -1):
                if data[j] == 0x0a and j + 1 < len(data):
                    length_byte = data[j + 1]
                    if length_byte in (0x05, 0x14, 0x15):
                        if j == 0 or (data[j - 1] & 0x80) == 0:
                            hdr_start = j
                            break

            # Parse frame_id and timestamp from the protobuf header
            frame_id, timestamp_ms = _parse_message_metadata(data, marker_pos)

            boundaries.append((hdr_start, nal_pos, frame_id, timestamp_ms))

        idx = marker_pos + 5

    return boundaries


def extract_clean_h264(data: bytes):
    """
    Extract a clean H264 Annex B bitstream from raw binary data by removing
    protobuf message headers and file-level metadata.

    Returns (h264_data, frame_metadata_list) where frame_metadata_list is a list
    of (frame_id, timestamp_ms) tuples, one per message, in decode order.
    """
    boundaries = _find_message_boundaries(data)

    if not boundaries:
        first_nal = data.find(b'\x00\x00\x00\x01')
        if first_nal != -1:
            return data[first_nal:], []
        return b'', []

    clean_parts = []
    frame_meta = []
    for i, (hdr_start, nal_pos, frame_id, timestamp_ms) in enumerate(boundaries):
        if i + 1 < len(boundaries):
            next_hdr_start = boundaries[i + 1][0]
            clean_parts.append(data[nal_pos:next_hdr_start])
        else:
            clean_parts.append(data[nal_pos:])
        frame_meta.append((frame_id, timestamp_ms))

    return b''.join(clean_parts), frame_meta


# ---------------------------------------------------------------------------
# Video file discovery
# ---------------------------------------------------------------------------

def _parse_datetime_from_filename(filename: str):
    """Extract datetime from filename patterns like '...20260603152400...'."""
    match = re.search(r"(\d{8}_\d{6})", filename)
    if match:
        return match.group(1)
    match = re.search(r"(?<!\d)(\d{14})(?!\d)", filename)
    if match:
        return match.group(1)
    match = re.search(r"\.(\d{14})", filename)
    if match:
        return match.group(1)
    return None


def map_video_files(folder_path: str) -> dict:
    """
    Scan the video folder and group raw video data files by camera.

    File naming convention:
      <camera_name>.<split_index>.<timestamp>

    Returns a dict mapping camera_name -> list of file paths (sorted by timestamp).
    """
    video_dir = Path(folder_path)

    # Known output directory names to skip
    _skip_dirs = {"jpeg", "jpg", "mp4", "h264", "h265", "bin", "txt", "pcd"}

    camera_files = {}
    all_files = []

    for item in video_dir.iterdir():
        if item.is_dir() and item.name in _skip_dirs:
            continue
        if item.is_dir():
            # Camera subdirectory
            camera_name = item.name
            files_in_dir = sorted(
                [str(p) for p in item.iterdir() if p.is_file()],
                key=lambda x: Path(x).name,
            )
            if files_in_dir:
                camera_files[camera_name] = files_in_dir
        elif item.is_file():
            all_files.append(str(item))

    # If files are directly in the video folder (not in subdirs), group by name prefix
    if all_files and not camera_files:
        for fpath in sorted(all_files):
            name = Path(fpath).name
            # Extract camera name: part before the first ".00000" or similar split marker
            parts = name.split(".")
            if len(parts) >= 2 and parts[1].isdigit():
                camera_name = parts[0]
            else:
                camera_name = Path(fpath).stem

            if camera_name not in camera_files:
                camera_files[camera_name] = []
            camera_files[camera_name].append(fpath)

    return camera_files


# ---------------------------------------------------------------------------
# Unpack: extract H264 from raw files and decode to JPEG
# ---------------------------------------------------------------------------

class Unpack:
    """Extract H264 video from raw binary files and decode to JPEG frames."""

    def __init__(self, file_path: str, save_path: str, mode: str = ""):
        self.file_path = file_path
        self.save_path = save_path
        self.mode = mode
        self.topic_name = ""
        self.frame_meta = []

    def read_and_extract(self):
        """Read raw binary file and extract clean H264 bitstream."""
        logging.info(f"Reading: {self.file_path}")

        with open(self.file_path, "rb") as f:
            raw_data = f.read()

        if len(raw_data) == 0:
            logging.warning(f"Empty file: {self.file_path}")
            return False

        h264_data, frame_meta = extract_clean_h264(raw_data)

        if len(h264_data) == 0:
            logging.warning(f"No H264 data found in: {self.file_path}")
            return False

        # Determine topic name and output directory.
        file_path_obj = Path(self.file_path)
        self.topic_name = file_path_obj.parent.name
        save_dir = os.path.join(self.save_path, self.topic_name)
        os.makedirs(save_dir, exist_ok=True)

        # Write clean H264 to temp file for OpenCV decoding.
        h264_filename = os.path.splitext(file_path_obj.name)[0] + ".h264"
        h264_path = os.path.join(save_dir, h264_filename)

        with open(h264_path, "wb") as f:
            f.write(h264_data)

        logging.info(f"H264 extracted: {h264_path} ({len(h264_data)} bytes)")

        # Open with OpenCV
        cap = cv2.VideoCapture(h264_path)
        if not cap.isOpened():
            logging.error(f"OpenCV cannot open: {h264_path}")
            return False

        self.video_cap = cap
        self.save_dir = save_dir
        self.h264_path = h264_path
        self.frame_meta = frame_meta
        self.total_frames = int(cap.get(cv2.CAP_PROP_FRAME_COUNT))
        logging.info(f"Video has {self.total_frames} frames, "
                     f"{len(frame_meta)} metadata entries")
        return True

    def decode_frames(self):
        """Decode all frames from the H264 video and save as JPEG."""
        if not hasattr(self, 'video_cap'):
            logging.error("No video opened. Call read_and_extract() first.")
            return

        frame_idx = 0
        while True:
            ret, img = self.video_cap.read()
            if not ret:
                break

            # Use frame_id and timestamp from protobuf metadata for naming.
            # Format: {topic_name}_{frame_id}_{timestamp_ms}.jpg
            if frame_idx < len(self.frame_meta):
                frame_id, timestamp_ms = self.frame_meta[frame_idx]
                if frame_id and timestamp_ms:
                    img_name = os.path.join(
                        self.save_dir,
                        f"{self.topic_name}_{frame_id}_{timestamp_ms}.jpg",
                    )
                else:
                    # Fallback: sequential numbering if metadata is missing
                    img_name = os.path.join(
                        self.save_dir,
                        f"{self.topic_name}_{frame_idx:06d}.jpg",
                    )
            else:
                # More frames than metadata — fallback to sequential
                img_name = os.path.join(
                    self.save_dir,
                    f"{self.topic_name}_{frame_idx:06d}.jpg",
                )
            try:
                if self.mode == "bev_mode":
                    cv2.imwrite(img_name, img, [int(cv2.IMWRITE_JPEG_QUALITY), 95])
                else:
                    cv2.imencode('.jpg', img)[1].tofile(img_name)
            except Exception as e:
                logging.error(f"Error saving image {img_name}: {e}")

            frame_idx += 1
            if frame_idx % 100 == 0:
                logging.info(f"  Decoded {frame_idx} frames...")

        logging.info(f"Total {frame_idx} frames saved to {self.save_dir}")
        self.video_cap.release()

    def cleanup(self):
        """Remove the intermediate .h264 file."""
        if hasattr(self, 'h264_path') and os.path.exists(self.h264_path):
            try:
                os.remove(self.h264_path)
                logging.info(f"Cleaned up: {self.h264_path}")
            except Exception as e:
                logging.error(f"Error deleting {self.h264_path}: {e}")

    def run(self):
        """Full pipeline: extract, decode, cleanup."""
        if self.read_and_extract():
            self.decode_frames()
            self.cleanup()


# ---------------------------------------------------------------------------
# Multi-threaded processing
# ---------------------------------------------------------------------------

def process_files_in_dir(dir_name: str, file_paths: list, save_path: str, mode: str):
    """Process all video files for one camera directory."""
    logging.info(f"Thread started: processing camera '{dir_name}' ({len(file_paths)} files)")

    # Sort files by name (which encodes timestamp order)
    file_paths_sorted = sorted(file_paths, key=lambda x: Path(x).name)

    for file_path in file_paths_sorted:
        try:
            logging.info(f"Processing: {file_path}")
            unpack = Unpack(file_path, save_path, mode)
            unpack.run()
        except Exception as e:
            logging.error(f"Failed to process {file_path}: {e}", exc_info=True)

    logging.info(f"Thread finished: camera '{dir_name}'")


def process_cameras_with_threads(camera_files: dict, save_path: str, mode: str):
    """Process all cameras in parallel using threads."""
    threads = []

    for camera_name, file_paths in camera_files.items():
        thread = threading.Thread(
            target=process_files_in_dir,
            args=(camera_name, file_paths, save_path, mode),
        )
        threads.append(thread)
        thread.start()

    for thread in threads:
        thread.join()

    logging.info("All cameras processed.")


# ---------------------------------------------------------------------------
# Main
# ---------------------------------------------------------------------------

def main():
    logging.basicConfig(
        level=logging.INFO,
        format="%(asctime)s - %(levelname)s - %(message)s",
    )

    if len(sys.argv) < 3:
        logging.error(
            f"Usage: python {sys.argv[0]} <video_folder> <output_folder> [mode]\n"
            f"  video_folder: path containing camera subdirectories with raw video files\n"
            f"  output_folder: path to save JPEG images\n"
            f"  mode: optional, 'bev_mode' for alternate naming"
        )
        sys.exit(1)

    video_folder = sys.argv[1]
    output_folder = sys.argv[2]
    mode = sys.argv[3] if len(sys.argv) >= 4 else ""

    if not os.path.isdir(video_folder):
        logging.error(f"Video folder not found: {video_folder}")
        sys.exit(1)

    logging.info(f"Scanning video folder: {video_folder}")
    camera_files = map_video_files(video_folder)

    if not camera_files:
        logging.error(f"No video files found in: {video_folder}")
        sys.exit(1)

    for cam, files in camera_files.items():
        logging.info(f"  Camera '{cam}': {len(files)} file(s)")

    process_cameras_with_threads(camera_files, output_folder, mode)
    logging.info("Done!")


if __name__ == "__main__":
    main()
