#include <rclcpp/rclcpp.hpp>
#include <fstream>
#include <sensor_msgs/msg/image.hpp>
#include <sensor_msgs/msg/point_cloud2.hpp>
#include <cv_bridge/cv_bridge.hpp>
#include <opencv2/opencv.hpp>
#include <filesystem>
#include <map>
#include <chrono>
#include <thread>
#include <mutex>
#include <vector>
#include <deque>
#include <termios.h>
#include <unistd.h>
#include <csignal>
#include <algorithm>

namespace fs = std::filesystem;

// 话题列表
const std::vector<std::string> IMAGE_TOPICS = {
    "center_front", "center_right", "surrounding_back",
    "surrounding_front", "surrounding_left", "surrounding_right"
};

const std::vector<std::string> POINT_CLOUD_TOPICS = {
    "left_back", "left_front", "right_back", "right_front", "top_front"
};

// 发布模式枚举
enum class PublishMode {
    SEQUENTIAL,
    FROM_TIMESTAMP,
    LOOP_TIMESTAMP
};

// 帧数据结构，包含图像和点云
struct FrameData {
    std::map<std::string, sensor_msgs::msg::Image::SharedPtr> images;
    std::map<std::string, sensor_msgs::msg::PointCloud2::SharedPtr> point_clouds;
};

// 全局变量用于信号处理
static struct termios old_term;
class SensorSimulator;
static SensorSimulator* simulator_instance = nullptr; // 全局指针，用于信号处理访问实例

// 信号处理函数
void signal_handler(int signum) {
    if (simulator_instance) {
        // simulator_instance->set_running(false);
        tcsetattr(STDIN_FILENO, TCSANOW, &old_term);
        RCLCPP_INFO(rclcpp::get_logger("data_reader3"), "捕获到 Ctrl+C，正在退出并恢复终端...");
    }
}

class SensorSimulator : public rclcpp::Node {
public:
    SensorSimulator() : Node("data_reader3"), rate_(10), running_(true), auto_play_(true) {
        // 保存实例指针以供信号处理使用
        simulator_instance = this;

        // 注册信号处理程序
        signal(SIGINT, signal_handler);

        // 保存初始终端设置
        tcgetattr(STDIN_FILENO, &old_term);

        // 声明参数
        declare_parameter("mode", "sequential");
        declare_parameter("start_timestamp", 0);
        declare_parameter("loop_timestamp", 0);
        declare_parameter("data_path", "/home/lucas/test_data/PC/fetch_logs_20250221_085300_LAAAPLDL7R1000358_YK-T/perception/record");

        // 获取参数
        std::string mode_str = get_parameter("mode").as_string();
        start_ts_ = static_cast<uint64_t>(get_parameter("start_timestamp").as_int());
        loop_ts_ = static_cast<uint64_t>(get_parameter("loop_timestamp").as_int());
        data_path_ = get_parameter("data_path").as_string();

        // 拼接实际路径
        jpeg_path_ = data_path_ + "/jpeg";
        bin_path_ = data_path_ + "/bin";

        if (mode_str == "from_timestamp") {
            mode_ = PublishMode::FROM_TIMESTAMP;
            RCLCPP_INFO(this->get_logger(), "模式：从指定时间戳开始，起始时间戳：%lu", start_ts_);
        } else if (mode_str == "loop_timestamp") {
            mode_ = PublishMode::LOOP_TIMESTAMP;
            RCLCPP_INFO(this->get_logger(), "模式：循环指定时间戳，循环时间戳：%lu", loop_ts_);
        } else {
            mode_ = PublishMode::SEQUENTIAL;
            RCLCPP_INFO(this->get_logger(), "模式：顺序播放");
        }

        // 初始化发布者
        for (const auto& topic : IMAGE_TOPICS) {
            publishers_[topic] = create_publisher<sensor_msgs::msg::Image>(topic, 10);
            RCLCPP_INFO(this->get_logger(), "创建图像话题发布者：%s", topic.c_str());
        }
        for (const auto& topic : POINT_CLOUD_TOPICS) {
            pc_publishers_[topic] = create_publisher<sensor_msgs::msg::PointCloud2>(topic, 10);
            RCLCPP_INFO(this->get_logger(), "创建点云话题发布者：%s", topic.c_str());
        }

        // 加载文件路径
        load_file_paths();

        // 启动线程
        load_thread_ = std::thread(&SensorSimulator::load_loop, this);
        publish_thread_ = std::thread(&SensorSimulator::publish_loop, this);
        input_thread_ = std::thread(&SensorSimulator::input_loop, this);

        RCLCPP_INFO(this->get_logger(), "数据路径：%s，JPEG路径：%s，BIN路径：%s", 
                    data_path_.c_str(), jpeg_path_.c_str(), bin_path_.c_str());
        RCLCPP_INFO(this->get_logger(), "键盘控制：'s' 进入单帧模式，'n' 下一帧，'a' 恢复自动播放，'q' 退出");
        RCLCPP_INFO(this->get_logger(), "线程已启动：加载线程，发布线程，输入线程");
    }

    ~SensorSimulator() {
        running_ = false;
        RCLCPP_INFO(this->get_logger(), "正在关闭...");
        if (load_thread_.joinable()) load_thread_.join();
        if (publish_thread_.joinable()) publish_thread_.join();
        if (input_thread_.joinable()) input_thread_.join();
        reset_terminal();
        RCLCPP_INFO(this->get_logger(), "所有线程已结束，终端已重置。");
        simulator_instance = nullptr;
    }

    void set_running(bool value) {
        running_ = value;
    }

private:
    std::map<std::string, rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr> publishers_;
    std::map<std::string, rclcpp::Publisher<sensor_msgs::msg::PointCloud2>::SharedPtr> pc_publishers_;
    std::map<uint64_t, std::map<std::string, std::string>> file_map_;
    std::deque<std::pair<uint64_t, FrameData>> frame_queue_;
    std::mutex queue_mutex_;
    rclcpp::Rate rate_;
    std::thread load_thread_, publish_thread_, input_thread_;
    bool running_, auto_play_;
    uint64_t current_ts_ = 0;
    PublishMode mode_;
    uint64_t start_ts_, loop_ts_;
    std::string data_path_, jpeg_path_, bin_path_;
    const size_t MAX_QUEUE_SIZE = 50; // 缓存 5 秒数据 (10Hz * 5s = 50 帧)
    const size_t MIN_QUEUE_SIZE = 5;  // 最小队列大小

    // 键盘输入相关
    struct termios new_term_;

    void setup_terminal() {
        new_term_ = old_term;
        new_term_.c_lflag &= ~(ICANON | ECHO);
        tcsetattr(STDIN_FILENO, TCSANOW, &new_term_);
        RCLCPP_INFO(this->get_logger(), "终端设置为非规范模式以捕获键盘输入。");
    }

    void reset_terminal() {
        tcsetattr(STDIN_FILENO, TCSANOW, &old_term);
        RCLCPP_INFO(this->get_logger(), "终端恢复原始设置。");
    }

    uint64_t extract_timestamp(const std::string& filename) {
        size_t pos = filename.rfind('_');
        if (pos != std::string::npos) {
            std::string ts_str = filename.substr(pos + 1, filename.find('.') - pos - 1);
            try {
                return std::stoull(ts_str);
            } catch (const std::exception& e) {
                RCLCPP_WARN(this->get_logger(), "时间戳转换失败：%s，错误：%s", filename.c_str(), e.what());
            }
        }
        RCLCPP_WARN(this->get_logger(), "无法从文件名提取时间戳：%s", filename.c_str());
        return 0;
    }

    void load_file_paths() {
        for (const auto& topic : IMAGE_TOPICS) {
            std::string path = jpeg_path_ + "/" + topic;
            if (fs::exists(path)) {
                int file_count = 0;
                for (const auto& entry : fs::directory_iterator(path)) {
                    std::string filename = entry.path().filename().string();
                    uint64_t timestamp = extract_timestamp(filename);
                    if (timestamp > 0) {
                        file_map_[timestamp][topic] = entry.path().string();
                        file_count++;
                    }
                }
                RCLCPP_INFO(this->get_logger(), "从 %s 加载了 %d 个图像文件", path.c_str(), file_count);
            } else {
                RCLCPP_WARN(this->get_logger(), "图像路径 %s 不存在", path.c_str());
            }
        }

        for (const auto& topic : POINT_CLOUD_TOPICS) {
            std::string path = bin_path_ + "/" + topic;
            if (fs::exists(path)) {
                int file_count = 0;
                for (const auto& entry : fs::directory_iterator(path)) {
                    std::string filename = entry.path().filename().string();
                    uint64_t timestamp = extract_timestamp(filename);
                    if (timestamp > 0) {
                        file_map_[timestamp][topic] = entry.path().string();
                        file_count++;
                    }
                }
                RCLCPP_INFO(this->get_logger(), "从 %s 加载了 %d 个点云文件", path.c_str(), file_count);
            } else {
                RCLCPP_WARN(this->get_logger(), "点云路径 %s 不存在", path.c_str());
            }
        }

        RCLCPP_INFO(this->get_logger(), "总计加载时间戳数量：%zu", file_map_.size());
    }

    void load_batch(uint64_t start_ts, size_t count) {
        RCLCPP_INFO(this->get_logger(), "load_batch");
        // std::lock_guard<std::mutex> lock(queue_mutex_);
        size_t loaded = 0;
        RCLCPP_INFO(this->get_logger(), "load_batch%d",start_ts);
        auto it = file_map_.lower_bound(start_ts);
        RCLCPP_INFO(this->get_logger(), "load_batch%d",start_ts);
        for (auto it = file_map_.lower_bound(start_ts); it != file_map_.end() && loaded < count; ++it) {
            RCLCPP_INFO(this->get_logger(), "load_batch iter");
            uint64_t ts = it->first;
            FrameData frame_data;
            int image_count = 0, pc_count = 0;
            std::vector<std::string> missing_topics;

            for (const auto& topic : IMAGE_TOPICS) {
                if (it->second.find(topic) != it->second.end()) {
                    std::string path = it->second.at(topic);
                    cv::Mat image = cv::imread(path, cv::IMREAD_COLOR);
                    if (!image.empty()) {
                        frame_data.images[topic] = cv_bridge::CvImage(std_msgs::msg::Header(), "bgr8", image).toImageMsg();
                        image_count++;
                    } else {
                        RCLCPP_WARN(this->get_logger(), "加载图像失败：%s", path.c_str());
                    }
                } else {
                    missing_topics.push_back(topic);
                }
            }

            for (const auto& topic : POINT_CLOUD_TOPICS) {
                if (it->second.find(topic) != it->second.end()) {
                    std::string path = it->second.at(topic);
                    std::ifstream file(path, std::ios::binary);
                    if (file.is_open()) {
                        file.seekg(0, std::ios::end);
                        size_t size = file.tellg();
                        file.seekg(0, std::ios::beg);
                        std::vector<float> data(size / sizeof(float));
                        file.read(reinterpret_cast<char*>(data.data()), size);
                        file.close();

                        auto msg = std::make_shared<sensor_msgs::msg::PointCloud2>();
                        msg->height = 1;
                        msg->width = data.size() / 4; // 每点 4 个 float (x, y, z, intensity)
                        msg->fields.resize(4);
                        msg->fields[0].name = "x"; msg->fields[0].offset = 0; msg->fields[0].datatype = 7; msg->fields[0].count = 1;
                        msg->fields[1].name = "y"; msg->fields[1].offset = 4; msg->fields[1].datatype = 7; msg->fields[1].count = 1;
                        msg->fields[2].name = "z"; msg->fields[2].offset = 8; msg->fields[2].datatype = 7; msg->fields[2].count = 1;
                        msg->fields[3].name = "intensity"; msg->fields[3].offset = 12; msg->fields[3].datatype = 7; msg->fields[3].count = 1;
                        msg->is_bigendian = false;
                        msg->point_step = 16; // 4 floats * 4 bytes
                        msg->row_step = msg->point_step * msg->width;
                        msg->data.assign(reinterpret_cast<uint8_t*>(data.data()), 
                                       reinterpret_cast<uint8_t*>(data.data()) + size);
                        msg->is_dense = true;
                        frame_data.point_clouds[topic] = msg;
                        pc_count++;
                    } else {
                        RCLCPP_WARN(this->get_logger(), "加载点云失败：%s", path.c_str());
                    }
                } else {
                    missing_topics.push_back(topic);
                }
            }

            if (!missing_topics.empty()) {
                std::string missing_str = std::accumulate(missing_topics.begin(), missing_topics.end(), std::string(),
                    [](const std::string& a, const std::string& b) { return a.empty() ? b : a + ", " + b; });
                RCLCPP_INFO(this->get_logger(), "时间戳 %lu 数据不完整，缺少话题：%s", ts, missing_str.c_str());
            }

            frame_queue_.push_back({ts, frame_data});
            loaded++;
            RCLCPP_INFO(this->get_logger(), "从 %lu 加载数据到队列：%d 个图像，%d 个点云", ts, image_count, pc_count);
        }
    }

    void load_loop() {
        auto it = (mode_ == PublishMode::FROM_TIMESTAMP) ? file_map_.lower_bound(start_ts_) : file_map_.begin();
        while (running_) {
            RCLCPP_INFO(this->get_logger(), "load_looping....");
            if (mode_ == PublishMode::LOOP_TIMESTAMP) {
                std::lock_guard<std::mutex> lock(queue_mutex_);
                if (frame_queue_.empty() || frame_queue_.front().first != loop_ts_) {
                    frame_queue_.clear();
                    load_batch(loop_ts_, 1);
                }
                RCLCPP_INFO(this->get_logger(), "为循环时间戳 %lu 加载数据，队列大小：%zu", loop_ts_, frame_queue_.size());
                std::this_thread::sleep_for(std::chrono::seconds(1));
                continue;
            }

            if (it == file_map_.end()) {
                RCLCPP_INFO(this->get_logger(), "加载线程到达 file_map 末尾");
                break;
            }

            std::lock_guard<std::mutex> lock(queue_mutex_);
            size_t queue_size = frame_queue_.size();
            RCLCPP_INFO(this->get_logger(), "load_looping....queue_size%d",queue_size);
            if (queue_size < MAX_QUEUE_SIZE) {
                uint64_t next_ts = it->first;
                load_batch(next_ts, MAX_QUEUE_SIZE - queue_size);
                it = file_map_.lower_bound(next_ts + (MAX_QUEUE_SIZE - queue_size) * 100); // 假设每帧间隔 100ms
                RCLCPP_INFO(this->get_logger(), "加载数据到队列，当前队列大小：%zu", frame_queue_.size());
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
        }
    }

    void publish_frame(uint64_t ts) {
        auto msg_time = rclcpp::Time(static_cast<int64_t>(ts * 1e6));
        std::lock_guard<std::mutex> lock(queue_mutex_);
        int image_published = 0, pc_published = 0;

        if (!frame_queue_.empty() && frame_queue_.front().first == ts) {
            auto& [timestamp, frame_data] = frame_queue_.front();
            for (const auto& [topic, msg] : frame_data.images) {
                msg->header.stamp = msg_time;
                publishers_[topic]->publish(*msg);
                image_published++;
            }
            for (const auto& [topic, msg] : frame_data.point_clouds) {
                msg->header.stamp = msg_time;
                pc_publishers_[topic]->publish(*msg);
                pc_published++;
            }
            frame_queue_.pop_front();
        } else if (!frame_queue_.empty()) {
            RCLCPP_WARN(this->get_logger(), "队列前端时间戳 %lu 与目标 %lu 不匹配，跳过", frame_queue_.front().first, ts);
        }

        RCLCPP_INFO(this->get_logger(), "发布时间戳 %lu 的帧：%d 个图像，%d 个点云，剩余队列大小：%zu", 
                     ts, image_published, pc_published, frame_queue_.size());
    }

    void input_loop() {
        setup_terminal();
        while (running_) {
            char c = getchar();
            if (c == 's') {
                auto_play_ = false;
                RCLCPP_INFO(this->get_logger(), "切换到单帧模式。按 'n' 下一帧，'a' 恢复自动播放");
            } else if (c == 'n' && !auto_play_) {
                std::lock_guard<std::mutex> lock(queue_mutex_);
                auto it = file_map_.find(current_ts_);
                if (it != file_map_.end() && std::next(it) != file_map_.end()) {
                    current_ts_ = std::next(it)->first;
                    publish_frame(current_ts_);
                    RCLCPP_INFO(this->get_logger(), "发布时间戳：%lu 的帧", current_ts_);
                } else {
                    RCLCPP_WARN(this->get_logger(), "当前时间戳 %lu 无下一帧", current_ts_);
                }
            } else if (c == 'a') {
                auto_play_ = true;
                RCLCPP_INFO(this->get_logger(), "切换到自动播放模式");
            } else if (c == 'q') {
                running_ = false;
                RCLCPP_INFO(this->get_logger(), "正在退出...");
                break;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    }

    void publish_loop() {
        if (mode_ == PublishMode::LOOP_TIMESTAMP) {
            while (running_) {
                publish_frame(loop_ts_);
                rate_.sleep();
            }
            RCLCPP_INFO(this->get_logger(), "循环模式结束");
            return;
        }

        auto it = (mode_ == PublishMode::FROM_TIMESTAMP) ? file_map_.lower_bound(start_ts_) : file_map_.begin();
        if (it != file_map_.end()) {
            current_ts_ = it->first;
            RCLCPP_INFO(this->get_logger(), "开始发布，从时间戳：%lu", current_ts_);
        } else {
            RCLCPP_WARN(this->get_logger(), "未找到起始时间戳 %lu 或之后的数据", start_ts_);
            return;
        }

        // 等待队列初始填充，至少 MIN_QUEUE_SIZE 帧，或数据不足时直接开始
        while (running_ && frame_queue_.size() < MIN_QUEUE_SIZE && file_map_.size() >= MIN_QUEUE_SIZE) {
            RCLCPP_INFO(this->get_logger(), "等待队列填充，至少需要 %zu 帧，当前：%zu", MIN_QUEUE_SIZE, frame_queue_.size());
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }

        while (running_ && it != file_map_.end()) {
            if (auto_play_) {
                current_ts_ = it->first;
                publish_frame(current_ts_);
                rate_.sleep();
                ++it;
            } else {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
        }
        RCLCPP_INFO(this->get_logger(), "顺序/从时间戳模式结束");
    }
};

int main(int argc, char** argv) {
    rclcpp::init(argc, argv);
    auto node = std::make_shared<SensorSimulator>();
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}