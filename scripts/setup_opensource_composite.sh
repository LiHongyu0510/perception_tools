#!/usr/bin/env bash
# 组装 perception_playback 编译所需的 opensource 目录
set -euo pipefail

LI_STUDY="${LI_STUDY:-/home/lihongyu/li_study}"
COMP="${LI_STUDY}/opensource_composite"
UNI="${UNI:-/home/lihongyu/Unicalib/mapping_cyberRT/third_party/opensource-x86_64}"
VTK="${VTK:-/home/lihongyu/Unicalib/mapping_cyberRT/third_party/VTK/install}"
META="${LI_STUDY}/MetaDriveOS"

if [[ ! -d "$UNI/include/opencv-4.1.0" ]]; then
  echo "[ERROR] 缺少 Unicalib opensource: $UNI"
  exit 1
fi
if [[ ! -d "$VTK/include/vtk-7.1" ]]; then
  echo "[ERROR] 缺少 VTK install: $VTK"
  exit 1
fi
if [[ ! -d "$META/lib/cmake/Qt5Widgets" ]]; then
  echo "[ERROR] 缺少 MetaDriveOS Qt cmake: $META/lib/cmake/Qt5Widgets"
  exit 1
fi

rm -rf "$COMP"
mkdir -p "$COMP/usr/include"

# 基础第三方库（opencv/pcl/boost/cyber 等）
cp -a "$UNI/include" "$COMP/"
cp -a "$UNI/lib" "$COMP/"

# VTK headers + 运行库
ln -sfn "$VTK/include/vtk-7.1" "$COMP/usr/include/vtk-7.1"
ln -sfn "$META/lib" "$COMP/usr/lib"

# Qt 5.12 运行库
ln -sfn "$META/lib" "$COMP/lib/qt-5.12.2"

echo "[OK] opensource composite: $COMP"
echo "  VTK headers : $VTK/include/vtk-7.1"
echo "  Qt cmake    : $META/lib/cmake/Qt5Widgets"
test -f "$COMP/usr/include/vtk-7.1/vtkSmartPointer.h"
test -f "$COMP/usr/lib/libvtkRenderingCore-7.1.so"
test -f "$COMP/lib/opencv-4.1.0/libopencv_core.so"
