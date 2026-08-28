#!/bin/bash

set -euo pipefail

DATASET="${1:-3301_0528_2003}"

if [[ ! "$DATASET" =~ ^[A-Za-z0-9._/-]+$ ]]; then
    echo "Invalid dataset path: $DATASET" >&2
    exit 1
fi

cd /home/docker/workspace/src/perception_tools/sensor_decode/lidar_decode
python3 lidar_decode.py ../../../../datasets/${DATASET}/record/ ../../../../datasets/${DATASET}/record/  --workers 16

cd /home/docker/workspace/src/perception_playback
./scripts/merge_files.sh ../../datasets/${DATASET}/perception/struct_data/

cd /home/docker/workspace/src/perception_playback/simulation_playback_5.0
./run.sh ../../../datasets/${DATASET}/
