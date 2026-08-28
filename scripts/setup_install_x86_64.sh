#!/usr/bin/env bash
# 组装 x86_64 版 install_x86_64（供 perception_playback 编译/运行）
set -euo pipefail

LI_STUDY="${LI_STUDY:-/home/lihongyu/li_study}"
INSTALL="${LI_STUDY}/install_x86_64"
COMMON_MAP_X86="${COMMON_MAP_X86:-/home/lihongyu/nas/Test/lihy/code/install/common_map}"
CYBER_LIB="${CYBER_LIB:-/home/lihongyu/Unicalib/mapping_cyberRT/third_party/opensource-x86_64/lib/cyber-10.0/libcyber.so}"

if [[ ! -f "$COMMON_MAP_X86/lib/libcommon_map.so" ]]; then
  echo "[ERROR] 找不到 x86 common_map: $COMMON_MAP_X86/lib/libcommon_map.so"
  exit 1
fi

if [[ "$(file -b "$COMMON_MAP_X86/lib/libcommon_map.so")" != *"x86-64"* ]]; then
  echo "[ERROR] common_map 不是 x86_64: $COMMON_MAP_X86/lib/libcommon_map.so"
  file "$COMMON_MAP_X86/lib/libcommon_map.so"
  exit 1
fi

rm -rf "$INSTALL"
mkdir -p "$INSTALL/lib"

ln -sfn "$COMMON_MAP_X86" "$INSTALL/common_map"
ln -sfn "$CYBER_LIB" "$INSTALL/lib/libcyber.so"

echo "[OK] x86 install_x86_64: $INSTALL"
file "$INSTALL/common_map/lib/libcommon_map.so"
file "$INSTALL/lib/libcyber.so"
