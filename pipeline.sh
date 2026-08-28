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
# 路径常量（自动检测，支持环境变量覆盖）
# ---------------------------------------------------------------------------
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

# perception_tools 根目录：默认取本脚本所在目录
PERCEPTION_TOOLS_DIR="${PERCEPTION_TOOLS_DIR:-$SCRIPT_DIR}"

# 数据集目录：优先 data/（本地开发），其次 Docker 默认路径
if [[ -n "${DATASETS_DIR:-}" ]]; then
    :
elif [[ -d "${SCRIPT_DIR}/data" ]]; then
    DATASETS_DIR="${SCRIPT_DIR}/data"
elif [[ -d "/home/docker/workspace/datasets" ]]; then
    DATASETS_DIR="/home/docker/workspace/datasets"
else
    DATASETS_DIR="${SCRIPT_DIR}/data"
fi

# perception_playback：按常见位置自动查找
if [[ -n "${PERCEPTION_PLAYBACK_DIR:-}" ]]; then
    :
elif [[ -d "${SCRIPT_DIR}/../perception_playback" ]]; then
    PERCEPTION_PLAYBACK_DIR="$(cd "${SCRIPT_DIR}/../perception_playback" && pwd)"
elif [[ -d "/home/docker/workspace/src/perception_playback" ]]; then
    PERCEPTION_PLAYBACK_DIR="/home/docker/workspace/src/perception_playback"
else
    PERCEPTION_PLAYBACK_DIR="${SCRIPT_DIR}/../perception_playback"
fi

WORKSPACE_DIR="${WORKSPACE_DIR:-$(dirname "$DATASETS_DIR")}"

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
normalize_dataset_input() {
    local raw="$1"
    # 去掉 ./ 前缀
    raw="${raw#./}"
    # 若 DATASETS_DIR 已是 .../data，输入 data/xxx 时去掉重复的 data/
    if [[ "$raw" == data/* ]] && [[ "$(basename "$DATASETS_DIR")" == "data" ]]; then
        raw="${raw#data/}"
    fi
    echo "$raw"
}

resolve_dataset() {
    local input
    input="$(normalize_dataset_input "$1")"
    local input_basename
    input_basename=$(basename "$input" .zip)
    
    # 检查是否存在 Primary 和 Secondary 的 zip 包
    local primary_zip="${DATASETS_DIR}/${input_basename}_Primary.zip"
    local secondary_zip="${DATASETS_DIR}/${input_basename}_Secondary.zip"
    local target_dir="${DATASETS_DIR}/${input_basename}"

    if [[ -f "$primary_zip" && -f "$secondary_zip" ]]; then
        log_info "检测到 Primary 和 Secondary 双节点数据包: $input_basename"
        DATASET_NAME="$input_basename"
        DATASET_DIR="$target_dir"

        if [[ -d "$DATASET_DIR" ]]; then
            log_warn "数据集目录已存在: $DATASET_DIR"
            log_warn "跳过合并解压（如需重新解压请先删除该目录）"
            extract_inner_zips "$DATASET_DIR"
            return
        else
            log_step "Step 1: 合并解压 Primary 和 Secondary 文件"
            local tmp_dir="${DATASETS_DIR}/tmp_merge_${input_basename}"
            rm -rf "$tmp_dir"
            mkdir -p "$tmp_dir/primary"
            mkdir -p "$tmp_dir/secondary"
            mkdir -p "$DATASET_DIR"
            
            log_info "解压 Primary: $primary_zip → $tmp_dir/primary"
            unzip -q -o "$primary_zip" -d "$tmp_dir/primary"
            log_info "解压 Secondary: $secondary_zip → $tmp_dir/secondary"
            unzip -q -o "$secondary_zip" -d "$tmp_dir/secondary"
            
            local pri_data_dir
            pri_data_dir="$(find_node_data_dir "$tmp_dir/primary" "$input_basename" "Primary")"
            extract_inner_zips "$pri_data_dir"
            
            local sec_data_dir
            sec_data_dir="$(find_node_data_dir "$tmp_dir/secondary" "$input_basename" "Secondary")"
            extract_inner_zips "$sec_data_dir"
            
            log_info "合并内容至: $DATASET_DIR (同名文件以 Primary 为准)"
            # 只合并已解压后的业务目录，避免把 *_Primary/*_Secondary 空壳目录带入最终数据集
            merge_extracted_tree "$sec_data_dir" "$DATASET_DIR"
            merge_extracted_tree "$pri_data_dir" "$DATASET_DIR"
            
            rm -rf "$tmp_dir"
            cleanup_residual_zips "$DATASET_DIR"
            
            log_info "合并解压完成: $DATASET_DIR"
            return
        fi
    fi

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
        
        # 处理可能的内部 zip 文件
        extract_inner_zips "$DATASET_DIR"
        return
    fi

    # 情况2: 输入是绝对路径 → 直接使用
    if [[ "$input" == /* && -d "$input" ]]; then
        DATASET_DIR="$input"
        DATASET_NAME=$(basename "$input")
        # 处理可能的内部 zip 文件
        extract_inner_zips "$DATASET_DIR"
        return
    fi

    # 情况3: 输入是数据集目录名 → 在 datasets/ 下查找
    local candidate="${DATASETS_DIR}/${input}"
    if [[ -d "$candidate" ]]; then
        DATASET_DIR="$candidate"
        DATASET_NAME="$(basename "$input")"
        extract_inner_zips "$DATASET_DIR"
        return
    fi

    # 相对路径：尝试当前工作目录
    if [[ -d "$(pwd)/${input}" ]]; then
        DATASET_DIR="$(cd "$(pwd)/${input}" && pwd)"
        DATASET_NAME="$(basename "$input")"
        extract_inner_zips "$DATASET_DIR"
        return
    fi

    log_error "找不到数据集: $1"
    log_error "已尝试: $candidate"
    log_error "       $(pwd)/${input}"
    exit 1
}

# ---------------------------------------------------------------------------
# 辅助: 定位 Primary/Secondary 解压后的数据根目录
# 兼容:
#   - 旧格式: <root>/<dataset_name>/
#   - 新格式: <root>/<dataset_name>_Primary/ 或 <dataset_name>_Secondary/
# ---------------------------------------------------------------------------
find_node_data_dir() {
    local root="$1"
    local basename="$2"
    local suffix="$3"

    if [[ -d "${root}/${basename}" ]]; then
        echo "${root}/${basename}"
        return
    fi
    if [[ -d "${root}/${basename}_${suffix}" ]]; then
        echo "${root}/${basename}_${suffix}"
        return
    fi

    # 兜底：若 root 下恰好只有一个子目录，则使用它
    local subdirs=()
    while IFS= read -r -d '' d; do
        subdirs+=("$d")
    done < <(find "$root" -mindepth 1 -maxdepth 1 -type d -print0 2>/dev/null)

    if [[ ${#subdirs[@]} -eq 1 ]]; then
        echo "${subdirs[0]}"
        return
    fi

    echo "$root"
}

# 将已解压节点目录中的业务内容合并到目标数据集
merge_extracted_tree() {
    local src_dir="$1"
    local dst_dir="$2"
    local item

    shopt -s nullglob
    for item in "$src_dir"/*; do
        local name
        name="$(basename "$item")"
        # 跳过残留 zip 与节点外壳目录
        if [[ "$name" == *.zip ]]; then
            continue
        fi
        if [[ "$name" == *_Primary || "$name" == *_Secondary ]]; then
            continue
        fi
        cp -a "$item" "$dst_dir"/
    done
    shopt -u nullglob
}

cleanup_residual_zips() {
    local target_dir="$1"
    rm -f \
        "${target_dir}/perception.zip" \
        "${target_dir}/record.zip" \
        "${target_dir}/location.zip"
    find "$target_dir" -maxdepth 1 -type f -name 'record__*.zip' -delete 2>/dev/null || true
}

# ---------------------------------------------------------------------------
# Step 1.5: 解压内部 zip
# 兼容:
#   1) 旧格式: perception.zip / record.zip
#   2) 新分包格式: perception.zip / location.zip / record__path__parts.zip
#      其中 record__video__surrounding_front.zip → 解压到 record/video/
# ---------------------------------------------------------------------------
extract_inner_zips() {
    local target_dir="$1"
    local changed=false
    local zip_file

    if [[ ! -d "$target_dir" ]]; then
        log_warn "内部解压目标不存在: $target_dir"
        return
    fi

    # 若目标目录下仍是未展开的 *_Primary / *_Secondary 外壳，先递归展开再上提
    # 顺序: Secondary 先、Primary 后，保证同名文件以 Primary 为准
    local nested
    for nested in "${target_dir}"/*_Secondary "${target_dir}"/*_Primary; do
        if [[ -d "$nested" ]]; then
            log_info "发现节点子目录 $(basename "$nested")，先解压内部 zip..."
            extract_inner_zips "$nested"
            merge_extracted_tree "$nested" "$target_dir"
            rm -rf "$nested"
            changed=true
        fi
    done

    if [[ -f "${target_dir}/perception.zip" ]]; then
        log_info "发现内部 perception.zip，开始解压..."
        unzip -q -o "${target_dir}/perception.zip" -d "${target_dir}"
        changed=true
    fi

    if [[ -f "${target_dir}/location.zip" ]]; then
        log_info "发现内部 location.zip，开始解压..."
        unzip -q -o "${target_dir}/location.zip" -d "${target_dir}"
        changed=true
    fi

    if [[ -f "${target_dir}/record.zip" ]]; then
        log_info "发现内部 record.zip，开始解压..."
        unzip -q -o "${target_dir}/record.zip" -d "${target_dir}"
        changed=true
    fi

    # 新格式分包: record__lidar_main__msop.zip → record/lidar_main/
    shopt -s nullglob
    for zip_file in "${target_dir}"/record__*.zip; do
        local zip_base rel_path dest_dir
        zip_base="$(basename "$zip_file" .zip)"
        rel_path="${zip_base//__//}"
        dest_dir="${target_dir}/$(dirname "$rel_path")"
        mkdir -p "$dest_dir"
        log_info "发现分包 ${zip_base}.zip → ${rel_path%/}/"
        unzip -q -o "$zip_file" -d "$dest_dir"
        changed=true
    done
    shopt -u nullglob

    if $changed; then
        cleanup_residual_zips "$target_dir"
        log_info "内部 zip 文件解压完毕"
    fi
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
    if [[ ! -d "$record_dir" && -d "${DATASET_DIR}/perception/record" ]]; then
        record_dir="${DATASET_DIR}/perception/record"
        log_info "检测到已重组数据集，使用 perception/record/ 作为 Lidar 解码输入"
    fi

    local has_lidar_airy=false
    local has_lidar_main=false
    local has_lidar_vanjee=false

    [[ -d "${record_dir}/lidar_airy" ]] && has_lidar_airy=true
    [[ -d "${record_dir}/lidar_main" ]] && has_lidar_main=true
    [[ -d "${record_dir}/vanjee_lidar" ]] && has_lidar_vanjee=true

    if ! $has_lidar_airy && ! $has_lidar_main && ! $has_lidar_vanjee; then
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

    cd "${PERCEPTION_TOOLS_DIR}/sensors_decode/lidar_decode"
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

    local record_dir="${DATASET_DIR}/record"
    if [[ ! -d "${record_dir}/video" && -d "${DATASET_DIR}/perception/record/video" ]]; then
        record_dir="${DATASET_DIR}/perception/record"
        log_info "检测到已重组数据集，使用 perception/record/ 作为解码输入"
    fi

    local video_dir="${record_dir}/video"
    local jpeg_dir="${record_dir}/jpeg"

    if [[ ! -d "$video_dir" ]]; then
        log_info "${video_dir} 不存在，跳过视频解码"
        return
    fi

    if [[ -d "$jpeg_dir" ]]; then
        local jpeg_count
        jpeg_count=$(find "$jpeg_dir" -type f -name "*.jpg" 2>/dev/null | wc -l)
        if [[ $jpeg_count -gt 0 ]]; then
            local timestamp_named_count
            timestamp_named_count=$(find "$jpeg_dir" -type f -name "*.jpg" 2>/dev/null \
                | awk '/_[0-9]+_[0-9]{13}\.jpg$/ {count++} END {print count + 0}')
            if [[ $timestamp_named_count -gt 0 ]]; then
                log_info "${jpeg_dir} 已有 $jpeg_count 张图像，其中 $timestamp_named_count 张包含时间戳命名，跳过视频解码"
                return
            fi

            local backup_dir="${jpeg_dir}.bad_names.$(date +%Y%m%d%H%M%S)"
            log_warn "${jpeg_dir} 已有 $jpeg_count 张图像，但未发现 frame_id+timestamp 命名，备份旧目录后重新解码"
            log_warn "备份: ${jpeg_dir} → ${backup_dir}"
            mv "$jpeg_dir" "$backup_dir"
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
    python3 sensors_decode/h265_decode/h265_decode_perception.py \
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

    local playback_dir="${PERCEPTION_PLAYBACK_DIR}/simulation_playback_5.0"
    local playback_run="${playback_dir}/run.sh"
    local playback_bin="${playback_dir}/build/perception_playback"

    if [[ ! -x "$playback_run" ]]; then
        log_error "找不到 run.sh: $playback_run"
        exit 1
    fi

    if [[ ! -x "$playback_bin" ]]; then
        log_error "找不到可执行文件: $playback_bin"
        log_error "请先编译 perception_playback:"
        log_error "  cd ${playback_dir}"
        log_error "  ./build.sh"
        log_error "（需在 Docker 环境或已安装 MetaDriveOS install_x86_64/common_map 的 workspace 中编译）"
        exit 1
    fi

    log_info "数据集: ${DATASET_DIR}"
    log_info "启动命令: ${playback_run} ${DATASET_DIR}/"

    cd "$playback_dir"
    exec ./run.sh "${DATASET_DIR}/"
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
    log_info "工具目录:   $PERCEPTION_TOOLS_DIR"
    log_info "数据根目录: $DATASETS_DIR"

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
