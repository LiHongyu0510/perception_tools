# CHANGELOGS

## 2026-06-26 — pipeline.sh 支持双节点数据合并与嵌套 ZIP 解析

### 优化: `pipeline.sh` 数据处理流程升级

#### 1. 双节点（Primary/Secondary）合并解压

- 自动检测 `datasets/` 目录下同时存在的 `_Primary.zip` 和 `_Secondary.zip` 数据包。
- 分别独立解压到临时目录，合并时先拷贝 Secondary 的数据，再用 Primary 的内容进行覆盖。这确保了如 `perception/data` 下的参数配置文件等同名文件，始终以 Primary 包中的为准，统一生成为标准无后缀的数据目录（如 `fetch_log_...`），使后续的 Lidar/视频解码及回放流程能够无缝读取双节点数据。

#### 2. 内部嵌套 ZIP 自动解析

- 适配最新的数据打包格式，自动检测并解压数据集根目录下的 `perception.zip` 和 `record.zip`。
- 在双节点处理过程中，巧妙利用独立临时目录完成内部 ZIP 的解压，避免了 Secondary 覆盖 Primary 未解压原始 ZIP 的问题。

#### 3. 增强的向后兼容性

- 对于旧格式的单个 `.zip` 文件或已经直接拷贝好的目录，同样加入了对内部 `perception.zip`/`record.zip` 的自动检测与解压支持。

---



## 2026-06-05 — pipeline.sh 统一感知数据流水线 & YQ_S135_Ares 车型支持



### 新增: `pipeline.sh` 统一流水线脚本

将感知数据处理全流程合并为一个脚本：**解压 → 校验 → lidar 解码 → 视频解码 → 目录重组 → merge → 可视化**。

#### 用法

```bash
# 在 Docker 容器内执行
# cd /home/docker/workspace/src/perception_tools
# 从 zip 文件开始全流程
# ./pipeline.sh fetch_log_20260605151400_20260605151500_MNA132TYZ173301_YQ-S135_Ares_2.0.3.zip
# 处理已解压的数据集
# ./pipeline.sh fetch_log_20260604163400_20260604163500_MNA132TYZ173301_YQ-S135_Ares_2.0.3
# 只做数据处理，不启动可视化
# SKIP_PLAYBACK=1 ./pipeline.sh <dataset>
# 跳过已完成的步骤
# SKIP_LIDAR=1 SKIP_VIDEO=1 ./pipeline.sh <dataset>

docker start driveos_60121-lihongyu
# T1
docker exec -it driveos_60121-lihongyu bash

cd /home/docker/workspace/src/perception_tools
# SKIP_PLAYBACK=1 ./pipeline.sh <dataset>  数据处理
./process_data.sh

# T2
docker exec -it driveos_60121-lihongyu bash

cd /home/docker/workspace/src/perception_playback/simulation_playback_5.0

# ./run.sh /home/docker/workspace/src/perception_tools/data/  数据回放
./smart_run.sh

```



#### 环境变量


| 变量                | 默认值 | 说明                       |
| ----------------- | --- | ------------------------ |
| `SKIP_VIDEO=1`    | 0   | 跳过 H265 → JPEG 视频解码      |
| `SKIP_LIDAR=1`    | 0   | 跳过 lidar 点云解码            |
| `SKIP_MERGE=1`    | 0   | 跳过 struct_data merge     |
| `SKIP_PLAYBACK=1` | 0   | 跳过启动 perception_playback |
| `WORKERS=16`      | 16  | lidar 解码并行进程数            |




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


| 输入格式                 | 示例                                    |
| -------------------- | ------------------------------------- |
| 目录名（在 `datasets/` 下） | `fetch_log_20260605151400_...`        |
| `.zip` 文件路径          | `fetch_log_20260605151400_....zip`    |
| 绝对路径                 | `/home/docker/workspace/datasets/...` |




#### 幂等性

每个步骤在开始前检查输出是否已存在，已完成的步骤自动跳过：

- 解压: 检查目标目录是否已存在
- Lidar 解码: 检查 `record/bin/` 是否已有 `.bin` 文件
- 视频解码: 检查 `record/jpeg/` 是否已有 `.jpg` 文件
- Merge: 检查 `struct_data/` 是否已有 `merged_*` 文件

---



### 改动: 新增 YQ_S135_Ares 车型支持



#### 文件变更


| 文件                             | 变更                                                         |
| ------------------------------ | ---------------------------------------------------------- |
| `data_reader/include/Util.h`   | `CarType` 枚举新增 `YQ_S135_ARES`；新增 `product_model` 二维映射表     |
| `data_reader/include/Util.cpp` | 新增 `trimCopy()` 辅助函数；新增两参数 `getCarType(product, model)` 重载 |
| `data_reader/include/Config.h` | 新增 `YQ_S135_ARES` case 分支，加载 `PerceptionCfg_Ares.yaml`     |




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


| 脚本                           | 路径                                                    | 说明                               |
| ---------------------------- | ----------------------------------------------------- | -------------------------------- |
| `pipeline.sh`                | `src/perception_tools/pipeline.sh`                    | **新增** 统一流水线                     |
| `run_3301_0528_2003_once.sh` | `src/perception_tools/run_3301_0528_2003_once.sh`     | 旧版单次运行脚本（仅 lidar+merge+playback） |
| `decompression_data.sh`      | `src/perception_tools/decompression_data.sh`          | 旧版 tar.gz 格式处理脚本                 |
| `h265_decode_perception.py`  | `sensor_decode/h265_decode/h265_decode_perception.py` | H265 视频解码器                       |
| `lidar_decode.py`            | `sensor_decode/lidar_decode/lidar_decode.py`          | Lidar 点云解码器                      |
| `merge_files.sh`             | `../perception_playback/scripts/merge_files.sh`       | struct_data 序列化文件合并              |


