#!/usr/bin/env bash
# 创建/启动 driveos 开发容器
set -euo pipefail

IMAGE="${DRIVEOS_IMAGE:-192.168.2.10:80/driveos/driveos_60121:v1.0.2}"
CONTAINER="${DRIVEOS_CONTAINER:-driveos_60121-lihongyu}"
LI_STUDY="${LI_STUDY:-/home/lihongyu/li_study}"
WS="${LI_STUDY}/docker_workspace"
COMMON_MAP_X86="${COMMON_MAP_X86:-/home/lihongyu/nas/Test/lihy/code/install/common_map}"
CYBER_LIB="${CYBER_LIB:-/home/lihongyu/Unicalib/mapping_cyberRT/third_party/opensource-x86_64/lib/cyber-10.0/libcyber.so}"
VTK_ROOT="${VTK_ROOT:-/home/lihongyu/Unicalib/mapping_cyberRT/third_party/VTK}"
UNI="${UNI:-/home/lihongyu/Unicalib/mapping_cyberRT/third_party/opensource-x86_64}"
GENERATED_SRC="${GENERATED_SRC:-/home/lihongyu/Unicalib/automatic_calibration_ok/data/cyberrt_calibration_ws/src/generated}"
COMMON_MSGS_SRC="${COMMON_MSGS_SRC:-/home/lihongyu/Unicalib/automatic_calibration_ok/data/cyberrt_calibration_ws/src/common_msgs}"
DATA_DIR="${LI_STUDY}/perception_tools/data"

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
"${SCRIPT_DIR}/setup_docker_workspace.sh"

if [[ ! -f "$COMMON_MAP_X86/lib/libcommon_map.so" ]]; then
  echo "[ERROR] 找不到 x86 common_map: $COMMON_MAP_X86/lib/libcommon_map.so"
  exit 1
fi
if [[ "$(file -b "$COMMON_MAP_X86/lib/libcommon_map.so")" != *"x86-64"* ]]; then
  echo "[ERROR] common_map 不是 x86_64"
  exit 1
fi
echo "[OK] 使用 x86 common_map: $COMMON_MAP_X86"

if docker ps --format '{{.Names}}' | grep -qx "$CONTAINER"; then
  echo "[INFO] 容器已在运行: $CONTAINER"
  exit 0
fi

if docker ps -a --format '{{.Names}}' | grep -qx "$CONTAINER"; then
  echo "[INFO] 删除旧容器并重建（挂载配置可能已变更）: $CONTAINER"
  docker rm -f "$CONTAINER"
fi

HOST_UID="$(id -u)"
HOST_GID="$(id -g)"

echo "[INFO] 创建新容器: $CONTAINER"
docker run -d \
  --name "$CONTAINER" \
  --user "${HOST_UID}:${HOST_GID}" \
  --privileged \
  --network host \
  -e DISPLAY="${DISPLAY:-:0}" \
  -e QT_X11_NO_MITSHM=1 \
  -v /tmp/.X11-unix:/tmp/.X11-unix \
  -v "${WS}:/home/docker/workspace" \
  -v "${COMMON_MAP_X86}:/home/docker/workspace/install_x86_64/common_map:ro" \
  -v "${CYBER_LIB}:/home/docker/workspace/install_x86_64/lib/libcyber.so:ro" \
  -v "${LI_STUDY}/perception_playback:/home/docker/workspace/src/perception_playback" \
  -v "${LI_STUDY}/perception_tools:/home/docker/workspace/src/perception_tools" \
  -v "${GENERATED_SRC}:/home/docker/workspace/src/generated" \
  -v "${COMMON_MSGS_SRC}:/home/docker/workspace/src/common_msgs" \
  -v "${DATA_DIR}:/home/docker/workspace/datasets" \
  -v "${VTK_ROOT}:/home/docker/workspace/third_party/VTK:ro" \
  -v "${UNI}:/usr/local/opensource-x86_64" \
  -v /etc/localtime:/etc/localtime:ro \
  "$IMAGE" \
  sleep infinity

echo "[OK] 容器已创建并运行: $CONTAINER"
echo "[INFO] 安装编译/运行依赖..."
"${SCRIPT_DIR}/setup_driveos_deps.sh"
echo "进入容器: docker exec -it ${CONTAINER} bash"
