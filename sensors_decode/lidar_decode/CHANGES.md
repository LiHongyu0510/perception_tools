# 激光雷达点云解析工具 

---

## 一、lidar_decode: C++/ROS2 → 纯 Python

### 改动目的

将基于 ROS2 + PCL 的激光雷达点云解析 C++ 程序改为纯 Python 实现，**消除 ROS2、PCL、sensor_msgs 等重型依赖**，使代码可直接在任意 Python 3 环境下运行，无需 Docker 容器或交叉编译工具链。

### 改动内容

**新建文件：**

| 文件 | 说明 |
|---|---|
| `src/perception_tools/sensor_decode/lidar_decode/lidar_decode.py` | 纯 Python 版解码器（~870 行） |

**ROS/PCL 依赖替换：**

| 原 C++/ROS2 | Python 替代 |
|---|---|
| `rclcpp` (日志/定时器/发布者) | `print()` + `argparse` |
| `sensor_msgs::msg::PointCloud2` | Python `list[tuple]` 点云缓冲区 |
| `pcl::PointCloud<T>` | 无 — 直接写文件，不做中间 PCL 对象 |
| `pcl_conversions` | 移除 — 不经过 ROS 消息转换 |
| `ntohs` 网络字节序 | `struct.unpack(">H", ...)` |
| `std::thread` | `concurrent.futures.ThreadPoolExecutor` |
| `std::filesystem` | `pathlib.Path` |
| PCL point struct (`PCL_ADD_POINT4D` 等) | Python `tuple` / `float` |

**保留的 C++ 解码逻辑（完全一致）：**

- `Trigon` 正余弦查表（-90° ~ 450°，0.01° 精度）
- `SplitStrategyByAngle` 按方位角切帧
- `BlockIterator` 块间方位角增量/时间戳插值
- 速腾 HELIOS MSOP/DIFOP 二进制解析（标定角度、通道触发时序）
- `pointNum == 57600` 帧完整性检查（确保满一圈 360° 才保存）
- 后轴盲区点云过滤（azimuth 145°~180°/-180°~-145°, pitch -90°~-0.1°, distance < 3.5m + < 0.7m）
- Livox/Hesai `0xDDBB` / `0xCCAA` 两种数据包格式
- 坐标转换公式 `x = d*cos(v)*cos(h) + 0.03498*cos(h_az)`, `y = -d*cos(v)*sin(h) - 0.03498*sin(h_az)`, `z = d*sin(v)`

**零外部依赖** — 仅使用 Python 3 标准库（`struct`, `math`, `pathlib`, `argparse`, `re`, `threading`）。

### 执行命令

```bash
# 解析为 bin 文件（默认）
python3 lidar_decode.py ~/record/lidar_main/ ~/record/output

# 解析为 pcd 文件
python3 lidar_decode.py ~/record/lidar_main/ ~/record/output pcd

# 解析为 txt 文件（兼容 perception_playback 格式）
python3 lidar_decode.py ~/record/lidar_main/ ~/record/output txt

# BEV 模式 + txt 输出
python3 lidar_decode.py ~/record/ ~/record/output2 txt bev_mode
```

参数说明：
- `参数1`: 输入目录（包含 lidar 原始数据文件）
- `参数2`: 输出目录
- `参数3`: 输出格式 `bin`（默认）/ `pcd` / `txt`
- `参数4`: 可选, `bev_mode`（带时间戳的 BEV 模式）

---

## 二、lidar_decode: 新增 txt 输出格式

### 改动目的

新增 `txt` 输出格式，与 `perception_playback` 工具中点击"保存"按钮导出的点云 txt 文件格式一致（`ImageLoader.cpp:276`），便于后续流程直接使用。

### 改动内容

**修改文件：** `lidar_decode.py`

1. 构造参数 `save_pcd: bool` → `output_fmt: str`（`"bin"` / `"pcd"` / `"txt"`）
2. 输出目录用 `txt/` / `pcd/` / `bin/` 区分子目录
3. 新增三个 txt writer 方法：

```python
_write_txt_xyzi()           # x y z intensity 每行
_write_txt_xyzi_timestamp() # x y z intensity timestamp 每行
_write_txt_livox()          # Livox 全字段 txt
```

4. argparse `format` 选项扩展为 `bin|pcd|txt`

**txt 文件格式：** 每行空格分隔的 `x y z intensity`，与 `ImageLoader::loadLidarByTime()` 中 `std::to_string` 输出一致。

### 执行命令

```bash
python3 lidar_decode.py ~/record/lidar_main/ ~/record/output txt
```

