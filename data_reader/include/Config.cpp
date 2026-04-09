#include "Config.h"

namespace perception {
namespace base {
cv::FileStorage ConfigParam::config_params = cv::FileStorage();
std::map<int,PreprocessArgs> ConfigParam::preprocess_config = {};
std::vector<std::string> ConfigParam::lidar_topic ={};
std::vector<std::string> ConfigParam::camera_topic ={};

std::vector<int> ConfigParam::lidar_index = {};
std::vector<int> ConfigParam::camera_index = {};
std::vector<int> ConfigParam::camera_undistort_index = {};
std::vector<std::vector<int>> ConfigParam::image_shapes = {};

std::map<int, CameraArgs> ConfigParam::camera_params = {};
std::map<int, Eigen::Matrix4f> ConfigParam::lidar2imu = {};

std::vector<int> ConfigParam::blind_singleline_index = {};
std::vector<int> ConfigParam::blind_dabai_index = {};

std::vector<double> ConfigParam::map_origin = {0, 0, 0};
std::vector<std::vector<std::vector<cv::Point3f>>> ConfigParam::map_lines = {};
std::vector<std::pair<std::string, std::vector<cv::Point3f>>> ConfigParam::map_taffic_lights = {};
float ConfigParam::imu_height = 0;
std::string ConfigParam::model_path = "";
std::string ConfigParam::lidar_map_path = "";

unsigned long long ConfigParam::start_idx = 0;

Eigen::Matrix4f ConfigParam::imu2map = {};
Eigen::Matrix4f ConfigParam::map2imu = {};

CarType ConfigParam::car_type = UNKNOWN_CAR;
}
}