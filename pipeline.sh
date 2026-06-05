#!/bin/bash
#
# pipeline.sh — 统一感知数据流水线
#
# 将原始 fetch_log zip 包或已解压数据集，自动处理为 perception_playback 可视化
# 可加载的格式。包含: 解压、校验、lidar解码、视频解码、目录重组、merge、启动回放。
#
# 用法 (在 Docker 容器内执行):
#   ./pipeline.sh <dataset_name>
#   ./pipeline.sh <dataset_name>.zip
#   ./pipeline.sh /path/to/dataset_dir
#
# 示例:
#   ./pipeline.sh fetch_log_20260605151400_20260605151500_MNA132TYZ173301_YQ-S135_Ares_2.0.3
#   ./pipeline.sh /home/docker/workspace/datasets/fetch_log_...zip
#

set -euo pipefail

# ---------------------------------------------------------------------------
# 颜色输出
# ---------------------------------------------------------------------------
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

log_info()  { echo -e "${GREEN}[INFO]${NC}  $*"; }
log_warn()  { echo -e "${YELLOW}[WARN]${NC}  $*"; }
log_error() { echo -e "${RED}[ERROR]${NC} $*"; }
log_step()  { echo -e "\n${BLUE}========== $* ==========${NC}"; }

# ---------------------------------------------------------------------------
# 路径常量（容器内路径）
# ---------------------------------------------------------------------------
WORKSPACE_DIR="/home/docker/workspace"
DATASETS_DIR="${WORKSPACE_DIR}/datasets"
PERCEPTION_TOOLS_DIR="${WORKSPACE_DIR}/src/perception_tools"
PERCEPTION_PLAYBACK_DIR="${WORKSPACE_DIR}/src/perception_playback"

# ---------------------------------------------------------------------------
# 用法
# ---------------------------------------------------------------------------
usage() {
    cat <<EOF
用法: $0 <dataset>

  dataset 可以是:
    - 数据集目录名            (位于 ${DATASETS_DIR}/ 下)
    - .zip 文件路径           (会自动解压到 ${DATASETS_DIR}/)
    - 数据集目录的完整路径

示例:
    $0 fetch_log_20260605151400_20260605151500_MNA132TYZ173301_YQ-S135_Ares_2.0.3
    $0 /home/docker/workspace/datasets/fetch_log_...zip

环境变量:
    SKIP_VIDEO=1      跳过视频解码
    SKIP_LIDAR=1      跳过 lidar 解码
    SKIP_MERGE=1      跳过 struct_data merge
    SKIP_PLAYBACK=1   跳过启动 perception_playback
    WORKERS=16        lidar 解码并行数 (默认 16)
EOF
    exit 1
}

# ---------------------------------------------------------------------------
# Step 0: 解析输入 → DATASET_DIR / DATASET_NAME
# ---------------------------------------------------------------------------
resolve_dataset() {
    local input="$1"

    # 情况1: 输入是 .zip 文件 → 解压到 datasets/
    if [[ "$input" == *.zip ]]; then
        local zip_path
        if [[ "$input" == /* ]]; then
            zip_path="$input"
        else
            # 相对路径，尝试 datasets/ 下
            zip_path="${DATASETS_DIR}/${input}"
            if [[ ! -f "$zip_path" ]]; then
                # 尝试当前目录
                zip_path="$(pwd)/${input}"
            fi
        fi

        if [[ ! -f "$zip_path" ]]; then
            log_error "找不到 zip 文件: $input"
            exit 1
        fi

        local basename_nozip
        basename_nozip=$(basename "$zip_path" .zip)
        DATASET_NAME="$basename_nozip"
        DATASET_DIR="${DATASETS_DIR}/${DATASET_NAME}"

        if [[ -d "$DATASET_DIR" ]]; then
            log_warn "数据集目录已存在: $DATASET_DIR"
            log_warn "跳过解压（如需重新解压请先删除该目录）"
        else
            log_step "Step 1: 解压 zip 文件"
            # zip 内部有顶层目录 fetch_log_.../，所以解压到 datasets/ 即可
            log_info "解压: $zip_path → $DATASETS_DIR"
            unzip -o "$zip_path" -d "$DATASETS_DIR"

            if [[ ! -d "$DATASET_DIR" ]]; then
                log_error "解压失败或目录名不匹配，期望: $DATASET_DIR"
                log_error "解压后的内容:"
                ls -la "$DATASETS_DIR" | grep fetch_log || true
                exit 1
            fi
            log_info "解压完成: $DATASET_DIR"
        fi
        return
    fi

    # 情况2: 输入是绝对路径 → 直接使用
    if [[ "$input" == /* && -d "$input" ]]; then
        DATASET_DIR="$input"
        DATASET_NAME=$(basename "$input")
        return
    fi

    # 情况3: 输入是数据集目录名 → 在 datasets/ 下查找
    local candidate="${DATASETS_DIR}/${input}"
    if [[ -d "$candidate" ]]; then
        DATASET_DIR="$candidate"
        DATASET_NAME="$input"
        return
    fi

    log_error "找不到数据集: $input"
    log_error "已尝试: $candidate"
    exit 1
}

# ---------------------------------------------------------------------------
# Step 2: 校验目录结构
# ---------------------------------------------------------------------------
validate_structure() {
    log_step "Step 2: 校验目录结构"

    local errors=0

    check_dir() {
        local path="$1"
        local desc="$2"
        local required="${3:-false}"
        if [[ -d "$path" ]]; then
            local count
            count=$(find "$path" -type f 2>/dev/null | wc -l)
            log_info "  ✓ $desc 存在 ($count 个文件)"
            return 0
        else
            if [[ "$required" == "true" ]]; then
                log_error "  ✗ $desc 缺失: $path"
                errors=$((errors + 1))
            else
                log_warn "  ○ $desc 不存在 (可选): $path"
            fi
            return 0
        fi
    }

    echo "数据集: $DATASET_DIR"
    echo ""

    # 必需目录
    check_dir "${DATASET_DIR}/perception/data"        "perception/data/        (配置文件)"      true
    check_dir "${DATASET_DIR}/perception/struct_data" "perception/struct_data/ (序列化感知数据)" true

    # 可选目录
    check_dir "${DATASET_DIR}/record/video"           "record/video/          (原始 H265 视频)"
    check_dir "${DATASET_DIR}/record/jpeg"            "record/jpeg/           (已解码 JPEG)"
    check_dir "${DATASET_DIR}/record/lidar_airy"      "record/lidar_airy/     (Livox 雷达原始)"
    check_dir "${DATASET_DIR}/record/lidar_main"      "record/lidar_main/     (RoboSense 雷达原始)"
    check_dir "${DATASET_DIR}/record/bin"             "record/bin/            (已解码 Lidar bin)"
    check_dir "${DATASET_DIR}/perception/record"      "perception/record/     (已重组 record)"

    if [[ $errors -gt 0 ]]; then
        log_error "缺少 $errors 个必需目录，无法继续"
        exit 1
    fi

    # 检查 perception_playback 最终所需的关键文件
    echo ""
    log_info "检查 perception_playback 关键文件:"

    local config_files=(
        "calibration_param.yaml"
        "PerceptionCfg_Ares.yaml"
        "PerceptionCfg.yaml"
        "PerceptionCfg_3T.yaml"
        "PerceptionCfg_6T.yaml"
        "PerceptionCfg_PB.yaml"
        "PerceptionCfg_PC.yaml"
        "PerceptionCfg_PD.yaml"
        "PerceptionCfg_PS.yaml"
        "vehicle_info.json"
        "user_map.json"
    )

    local data_dir="${DATASET_DIR}/perception/data"
    local found_configs=0
    for f in "${config_files[@]}"; do
        if [[ -f "${data_dir}/${f}" ]]; then
            log_info "  ✓ $f"
            found_configs=$((found_configs + 1))
        fi
    done

    if [[ $found_configs -eq 0 ]]; then
        log_error "未找到任何感知配置文件，请检查 perception/data/ 目录"
        exit 1
    fi

    log_info "目录校验完成"
}

# ---------------------------------------------------------------------------
# Step 3: Lidar 点云解码
# ---------------------------------------------------------------------------
decode_lidar() {
    if [[ "${SKIP_LIDAR:-0}" == "1" ]]; then
        log_info "SKIP_LIDAR=1，跳过 lidar 解码"
        return
    fi

    local record_dir="${DATASET_DIR}/record"
    local has_lidar_airy=false
    local has_lidar_main=false

    [[ -d "${record_dir}/lidar_airy" ]] && has_lidar_airy=true
    [[ -d "${record_dir}/lidar_main" ]] && has_lidar_main=true

    if ! $has_lidar_airy && ! $has_lidar_main; then
        log_info "没有原始 lidar 数据，跳过解码"
        return
    fi

    if [[ -d "${record_dir}/bin" ]]; then
        local bin_count
        bin_count=$(find "${record_dir}/bin" -type f 2>/dev/null | wc -l)
        if [[ $bin_count -gt 0 ]]; then
            log_info "record/bin/ 已有 $bin_count 个文件，跳过 lidar 解码"
            return
        fi
    fi

    log_step "Step 3: Lidar 点云解码"

    local workers="${WORKERS:-16}"
    log_info "输入: ${record_dir}/"
    log_info "输出: ${record_dir}/bin/"
    log_info "并行数: $workers"

    cd "${PERCEPTION_TOOLS_DIR}/sensor_decode/lidar_decode"
    python3 lidar_decode.py "${record_dir}/" "${record_dir}/" --workers "$workers"

    # 验证输出
    if [[ -d "${record_dir}/bin" ]]; then
        local bin_count
        bin_count=$(find "${record_dir}/bin" -type f -name "*.bin" 2>/dev/null | wc -l)
        log_info "lidar 解码完成，生成 $bin_count 个 .bin 文件"
    else
        log_error "lidar 解码失败，未生成 bin/ 目录"
        exit 1
    fi
}

# ---------------------------------------------------------------------------
# Step 4: 视频解码 (H265 → JPEG)
# ---------------------------------------------------------------------------
decode_video() {
    if [[ "${SKIP_VIDEO:-0}" == "1" ]]; then
        log_info "SKIP_VIDEO=1，跳过视频解码"
        return
    fi

    local video_dir="${DATASET_DIR}/record/video"
    local jpeg_dir="${DATASET_DIR}/record/jpeg"

    if [[ ! -d "$video_dir" ]]; then
        log_info "record/video/ 不存在，跳过视频解码"
        return
    fi

    if [[ -d "$jpeg_dir" ]]; then
        local jpeg_count
        jpeg_count=$(find "$jpeg_dir" -type f -name "*.jpg" 2>/dev/null | wc -l)
        if [[ $jpeg_count -gt 0 ]]; then
            log_info "record/jpeg/ 已有 $jpeg_count 张图像，跳过视频解码"
            return
        fi
    fi

    log_step "Step 4: 视频解码 (H265 → JPEG)"

    # 检查视频源文件
    local video_files
    video_files=$(find "$video_dir" -type f 2>/dev/null | wc -l)
    if [[ $video_files -eq 0 ]]; then
        log_warn "record/video/ 目录为空，跳过视频解码"
        return
    fi
    log_info "找到 $video_files 个视频源文件"

    cd "${PERCEPTION_TOOLS_DIR}"
    python3 sensor_decode/h265_decode/h265_decode_perception.py \
        "${video_dir}/" "${jpeg_dir}/"

    # 验证输出
    if [[ -d "$jpeg_dir" ]]; then
        local jpeg_count
        jpeg_count=$(find "$jpeg_dir" -type f -name "*.jpg" 2>/dev/null | wc -l)
        log_info "视频解码完成，生成 $jpeg_count 张 JPEG 图像"
    else
        log_error "视频解码失败"
        exit 1
    fi
}

# ---------------------------------------------------------------------------
# Step 5: 重组目录结构 → perception_playback 期望格式
# ---------------------------------------------------------------------------
restructure_dirs() {
    log_step "Step 5: 重组目录结构"

    # perception_playback 期望:
    #   {DATASET}/
    #     perception/
    #       data/         ← 配置文件
    #       struct_data/  ← 序列化 bin
    #       record/
    #         jpeg/       ← 解码图像
    #         bin/        ← 解码 lidar bin

    local perception_dir="${DATASET_DIR}/perception"
    local record_dir="${DATASET_DIR}/record"

    # 如果 record/ 已经在 perception/ 下，无需移动
    if [[ -d "${perception_dir}/record" ]]; then
        log_info "perception/record/ 已存在，跳过移动"
    elif [[ -d "$record_dir" ]]; then
        log_info "移动 record/ → perception/record/"
        mv "$record_dir" "${perception_dir}/record/"
        log_info "移动完成"
    else
        log_warn "record/ 目录不存在，创建空的 perception/record/"
        mkdir -p "${perception_dir}/record"
    fi

    # 确保 perception/data/ 存在
    if [[ ! -d "${perception_dir}/data" ]]; then
        log_error "perception/data/ 不存在，无法继续"
        exit 1
    fi

    # 确保 perception/struct_data/ 存在
    if [[ ! -d "${perception_dir}/struct_data" ]]; then
        log_error "perception/struct_data/ 不存在，无法继续"
        exit 1
    fi

    # perception_playback 默认加载 PerceptionCfg.yaml，若不存在则从具体车型配置复制一份
    local default_cfg="${perception_dir}/data/PerceptionCfg.yaml"
    if [[ ! -f "$default_cfg" ]]; then
        # 按优先级查找可用的车型配置: Ares > 3T > 6T > PB > PC > PD > PS
        local candidate=""
        for cfg in "${perception_dir}/data/PerceptionCfg_Ares.yaml" \
                   "${perception_dir}/data/PerceptionCfg_3T.yaml" \
                   "${perception_dir}/data/PerceptionCfg_6T.yaml" \
                   "${perception_dir}/data/PerceptionCfg_PB.yaml" \
                   "${perception_dir}/data/PerceptionCfg_PC.yaml" \
                   "${perception_dir}/data/PerceptionCfg_PD.yaml" \
                   "${perception_dir}/data/PerceptionCfg_PS.yaml"; do
            if [[ -f "$cfg" ]]; then
                candidate="$cfg"
                break
            fi
        done
        if [[ -n "$candidate" ]]; then
            log_info "复制 $(basename "$candidate") → PerceptionCfg.yaml (回放默认配置)"
            cp "$candidate" "$default_cfg"
        else
            log_warn "未找到任何 PerceptionCfg_*.yaml，回放可能加载默认参数"
        fi
    fi

    # 最终验证
    echo ""
    log_info "最终目录结构:"
    local indent="  "
    for d in \
        "${perception_dir}/data" \
        "${perception_dir}/struct_data" \
        "${perception_dir}/record/jpeg" \
        "${perception_dir}/record/bin"; do
        if [[ -d "$d" ]]; then
            local count
            count=$(find "$d" -type f 2>/dev/null | wc -l)
            echo -e "${GREEN}  ✓${NC} $d ($count 个文件/子目录)"
        else
            echo -e "${YELLOW}  ○${NC} $d (不存在，可能影响回放)"
        fi
    done
}

# ---------------------------------------------------------------------------
# Step 6: Merge 序列化 struct_data 文件
# ---------------------------------------------------------------------------
merge_struct_data() {
    if [[ "${SKIP_MERGE:-0}" == "1" ]]; then
        log_info "SKIP_MERGE=1，跳过 struct_data merge"
        return
    fi

    local struct_dir="${DATASET_DIR}/perception/struct_data"

    # 检查是否已经有 merged 文件
    local merged_count
    merged_count=$(find "$struct_dir" -maxdepth 1 -type f -name "merged_*" 2>/dev/null | wc -l)
    if [[ $merged_count -gt 0 ]]; then
        log_info "struct_data/ 已有 $merged_count 个 merged 文件，跳过 merge"
        # 但需要检查 merged 文件是否在子目录里
        if [[ -d "${struct_dir}/struct_data" ]]; then
            log_info "发现嵌套 struct_data/ 目录，提升内容"
            mv "${struct_dir}/struct_data"/* "$struct_dir"/ 2>/dev/null || true
            rmdir "${struct_dir}/struct_data" 2>/dev/null || true
        fi
        return
    fi

    log_step "Step 6: Merge 序列化 struct_data 文件"

    log_info "目标目录: $struct_dir"
    cd "${PERCEPTION_PLAYBACK_DIR}"
    ./scripts/merge_files.sh "$struct_dir"

    log_info "Merge 完成"
}

# ---------------------------------------------------------------------------
# Step 7: 启动 perception_playback
# ---------------------------------------------------------------------------
launch_playback() {
    if [[ "${SKIP_PLAYBACK:-0}" == "1" ]]; then
        log_info "SKIP_PLAYBACK=1，跳过启动 perception_playback"
        return
    fi

    log_step "Step 7: 启动 perception_playback"

    local playback_run="${PERCEPTION_PLAYBACK_DIR}/simulation_playback_5.0/run.sh"
    if [[ ! -x "$playback_run" ]]; then
        log_error "找不到 run.sh: $playback_run"
        exit 1
    fi

    log_info "数据集: ${DATASET_NAME}"
    log_info "启动命令: ${playback_run} ../../../datasets/${DATASET_NAME}/"

    cd "${PERCEPTION_PLAYBACK_DIR}/simulation_playback_5.0"
    exec ./run.sh "../../../datasets/${DATASET_NAME}/"
}

# ---------------------------------------------------------------------------
# 主入口
# ---------------------------------------------------------------------------
main() {
    if [[ $# -lt 1 ]]; then
        usage
    fi

    local input="$1"

    echo ""
    echo "╔══════════════════════════════════════════════════════════════╗"
    echo "║       Perception Data Pipeline — 感知数据流水线              ║"
    echo "╚══════════════════════════════════════════════════════════════╝"
    echo ""

    # Step 0: 解析数据集路径
    resolve_dataset "$input"
    log_info "数据集目录: $DATASET_DIR"
    log_info "数据集名称: $DATASET_NAME"

    # Step 2: 校验目录结构
    validate_structure

    # Step 3: Lidar 点云解码
    decode_lidar

    # Step 4: 视频解码
    decode_video

    # Step 5: 重组目录
    restructure_dirs

    # Step 6: Merge 序列化文件
    merge_struct_data

    # Step 7: 启动 perception_playback
    launch_playback
}

main "$@"
