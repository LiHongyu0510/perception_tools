#!/usr/bin/env bash
# 搭建 Docker 内 /home/docker/workspace 目录结构
set -euo pipefail

LI_STUDY="${LI_STUDY:-/home/lihongyu/li_study}"
WS="${LI_STUDY}/docker_workspace"

mkdir -p "${WS}/datasets" "${WS}/install_x86_64/lib"

echo "[OK] Docker workspace 根目录: $WS"
