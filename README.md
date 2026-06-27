# CHANGELOGS

## 2026-06-05 — pipeline.sh 统一感知数据流水线 & YQ_S135_Ares 车型支持

### 新增: `pipeline.sh` 统一流水线脚本

将感知数据处理全流程合并为一个脚本：**解压 → 校验 → lidar 解码 → 视频解码 → 目录重组 → merge → 可视化**。

#### 用法

```bash
# 在 Docker 容器内执行
cd /home/docker/workspace/src/perception_tools

# 从 zip 文件开始全流程
./pipeline.sh fetch_log_20260605151400_20260605151500_MNA132TYZ173301_YQ-S135_Ares_2.0.3.zip

# 处理已解压的数据集
./pipeline.sh fetch_log_20260604163400_20260604163500_MNA132TYZ173301_YQ-S135_Ares_2.0.3

# 只做数据处理，不启动可视化
SKIP_PLAYBACK=1 ./pipeline.sh <dataset>

# 跳过已完成的步骤
SKIP_LIDAR=1 SKIP_VIDEO=1 ./pipeline.sh <dataset>
```
```bash
# 解码视频流
python3 sensors_decode/h265_decode/h265_decode_perception.py <video_folder> <output_folder> [bev_mode]
# 雷达点云
python3 sensors_decode/lidar_decode/lidar_decode.py <input_dir> [output_dir] [bin|pcd|txt] --workers 16
```
#### 环境变量

| 变量 | 默认值 | 说明 |
|---|---|---|
| `SKIP_VIDEO=1` | 0 | 跳过 H265 → JPEG 视频解码 |
| `SKIP_LIDAR=1` | 0 | 跳过 lidar 点云解码 |
| `SKIP_MERGE=1` | 0 | 跳过 struct_data merge |
| `SKIP_PLAYBACK=1` | 0 | 跳过启动 perception_playback |
| `WORKERS=16` | 16 | lidar 解码并行进程数 |

#### 处理步骤

```
Step 1: 解压 zip → datasets/
Step 2: 校验目录结构 (对照 perception_playback 期望格式)
Step 3: Lidar 点云解码 (MSOP/DIFOP + Livox → bin/)
Step 4: 视频解码 (H265 → JPEG)
Step 5: 重组目录 (record/ → perception/record/)
Step 6: Merge 序列化 struct_data
Step 7: 启动 perception_playback 可视化
```

#### perception_playback 期望的最终目录结构

```
{DATASET}/
  perception/
    data/              # 配置文件 (PerceptionCfg*.yaml, calibration_param.yaml, ...)
    struct_data/       # merge 后的序列化 bin 文件
    record/
      jpeg/            # 解码后的相机图像 ({camera}/ 子目录)
      bin/             # 解码后的 lidar 点云 ({sensor}/ 子目录)
```

#### 输入格式

脚本支持三种输入方式：

| 输入格式 | 示例 |
|---|---|
| 目录名（在 `datasets/` 下） | `fetch_log_20260605151400_...` |
| `.zip` 文件路径 | `fetch_log_20260605151400_....zip` |
| 绝对路径 | `/home/docker/workspace/datasets/...` |

#### 幂等性

每个步骤在开始前检查输出是否已存在，已完成的步骤自动跳过：
- 解压: 检查目标目录是否已存在
- Lidar 解码: 检查 `record/bin/` 是否已有 `.bin` 文件
- 视频解码: 检查 `record/jpeg/` 是否已有 `.jpg` 文件
- Merge: 检查 `struct_data/` 是否已有 `merged_*` 文件

---

### 改动: 新增 YQ_S135_Ares 车型支持

#### 文件变更

| 文件 | 变更 |
|---|---|
| `data_reader/include/Util.h` | `CarType` 枚举新增 `YQ_S135_ARES`；新增 `product_model` 二维映射表 |
| `data_reader/include/Util.cpp` | 新增 `trimCopy()` 辅助函数；新增两参数 `getCarType(product, model)` 重载 |
| `data_reader/include/Config.h` | 新增 `YQ_S135_ARES` case 分支，加载 `PerceptionCfg_Ares.yaml` |

#### 影响的车型识别逻辑

```
旧逻辑: getCarType(product_string)
新逻辑: getCarType(product_string, model_string)
        → 先查 product+model 组合映射
        → 未匹配则回退到 product 单字段映射
```

`product_model` 映射表当前包含:
```cpp
{{"YQ-S135", "Ares"}, YQ_S135_ARES}
```

#### 新增的配置文件

`YQ_S135_ARES` 车型使用 `PerceptionCfg_Ares.yaml` 作为感知配置。

---

### 相关脚本

| 脚本 | 路径 | 说明 |
|---|---|---|
| `pipeline.sh` | `src/perception_tools/pipeline.sh` | **新增** 统一流水线 |
| `run_3301_0528_2003_once.sh` | `src/perception_tools/run_3301_0528_2003_once.sh` | 旧版单次运行脚本（仅 lidar+merge+playback） |
| `decompression_data.sh` | `src/perception_tools/decompression_data.sh` | 旧版 tar.gz 格式处理脚本 |
| `h265_decode_perception.py` | `sensor_decode/h265_decode/h265_decode_perception.py` | H265 视频解码器 |
| `lidar_decode.py` | `sensor_decode/lidar_decode/lidar_decode.py` | Lidar 点云解码器 |
| `merge_files.sh` | `../perception_playback/scripts/merge_files.sh` | struct_data 序列化文件合并 |
