#!/usr/bin/env bash
# 在 driveos 容器内安装 perception_playback 编译依赖（仅需执行一次）
set -euo pipefail

CONTAINER="${DRIVEOS_CONTAINER:-driveos_60121-lihongyu}"

docker exec -u root "$CONTAINER" bash -lc '
set -e
export DEBIAN_FRONTEND=noninteractive
apt-get update -qq
apt-get install -y -qq \
  qtbase5-dev libqt5printsupport5 \
  libvtk7-dev libtbb2 libfmt-dev \
  fonts-noto-cjk fontconfig \
  python3-opencv python3-pip
fc-cache -fv >/dev/null 2>&1 || true
echo "[OK] 容器内依赖已安装: qtbase5-dev libqt5printsupport5 libvtk7-dev libtbb2 libfmt-dev fonts-noto-cjk python3-opencv"
'
