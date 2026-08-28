#!/usr/bin/env bash
#
# process_data.sh — 交互选择 data/ 下的 zip，自动跑数据处理（不启动回放）
#
# 用法 (在 Docker 容器内，perception_tools 目录):
#   ./process_data.sh
#
# 选择 fetch_log_..._Primary.zip 后，会去掉 "_Primary.zip" 得到数据集名，等价于:
#   SKIP_PLAYBACK=1 ./pipeline.sh fetch_log_...
#

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
DATA_DIR="${SCRIPT_DIR}/data"
PIPELINE="${SCRIPT_DIR}/pipeline.sh"

RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m'

log_info()  { echo -e "${GREEN}[INFO]${NC}  $*"; }
log_warn()  { echo -e "${YELLOW}[WARN]${NC}  $*"; }
log_error() { echo -e "${RED}[ERROR]${NC} $*"; }

dataset_from_zip() {
    local name="$1"
    if [[ "$name" == *_Primary.zip ]]; then
        echo "${name%_Primary.zip}"
    elif [[ "$name" == *_Secondary.zip ]]; then
        echo "${name%_Secondary.zip}"
    else
        echo "${name%.zip}"
    fi
}

if [[ ! -x "$PIPELINE" ]]; then
    log_error "找不到可执行的 pipeline.sh: $PIPELINE"
    exit 1
fi

if [[ ! -d "$DATA_DIR" ]]; then
    log_error "找不到 data 目录: $DATA_DIR"
    exit 1
fi

shopt -s nullglob
all_zips=("${DATA_DIR}"/*.zip)
shopt -u nullglob

if [[ ${#all_zips[@]} -eq 0 ]]; then
    log_error "data/ 下没有 .zip 文件: $DATA_DIR"
    exit 1
fi

# 有对应 Primary 时不重复列出 Secondary，避免同一包选两次
zip_names=()
for zip_path in "${all_zips[@]}"; do
    zip_name="$(basename "$zip_path")"
    if [[ "$zip_name" == *_Secondary.zip ]]; then
        dataset="$(dataset_from_zip "$zip_name")"
        if [[ -f "${DATA_DIR}/${dataset}_Primary.zip" ]]; then
            continue
        fi
    fi
    zip_names+=("$zip_name")
done

if [[ ${#zip_names[@]} -eq 0 ]]; then
    log_error "没有可选择的 zip 包"
    exit 1
fi

echo ""
echo "data/ 中的数据包:"
echo ""
for i in "${!zip_names[@]}"; do
    zip_name="${zip_names[$i]}"
    dataset="$(dataset_from_zip "$zip_name")"
    extra=""
    if [[ "$zip_name" == *_Primary.zip && -f "${DATA_DIR}/${dataset}_Secondary.zip" ]]; then
        extra="  [含 Secondary]"
    fi
    printf "  [%d] %s\n" "$((i + 1))" "$zip_name"
    printf "      dataset: %s%s\n" "$dataset" "$extra"
done
echo ""

choice=""
while true; do
    read -rp "请输入序号 (q 退出): " choice
    if [[ "$choice" == "q" || "$choice" == "Q" ]]; then
        echo "已取消"
        exit 0
    fi
    if [[ "$choice" =~ ^[1-9][0-9]*$ ]] && (( choice >= 1 && choice <= ${#zip_names[@]} )); then
        break
    fi
    log_warn "无效选择: $choice"
done

zip_name="${zip_names[$((choice - 1))]}"
dataset="$(dataset_from_zip "$zip_name")"

echo ""
log_info "选中: $zip_name"
log_info "数据集: $dataset"
log_info "执行: SKIP_PLAYBACK=1 ./pipeline.sh ${dataset}"
echo ""

cd "$SCRIPT_DIR"
SKIP_PLAYBACK=1 exec ./pipeline.sh "$dataset"
