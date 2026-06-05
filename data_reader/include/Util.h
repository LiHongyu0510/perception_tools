#ifndef SWEEPERPERCEPTION_UTIL_HPP
#define SWEEPERPERCEPTION_UTIL_HPP

#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <map>
#include "opencv2/imgproc.hpp"
#include "include/nlohmann/json.hpp"

enum CarType{
    UNKNOWN_CAR = 0,
    PA,
    PB,
    PC,
    PD,
    PS,
    PW,
    T6,
    NC_V3,
    YQ_S135_ARES
};

static std::map<std::string,CarType> product = {
    {"LC",PA},
    {"YK",PB},
    {"YK-T",PC},
    {"LZ-D",PD},
    {"AC-S",PS},
    {"AC-W",PW},
    {"YT-S",T6},
    {"NC-V3",NC_V3}
};  

static std::map<std::pair<std::string, std::string>,CarType> product_model = {
    {{"YQ-S135", "Ares"}, YQ_S135_ARES}
};

namespace perception {
namespace base {

nlohmann::json getJsonStream(const std::string &file_path,const std::string &dist_root);

std::string getJsonField(nlohmann::json &data,std::string field);

CarType getCarType(const std::string& str);
CarType getCarType(const std::string& product, const std::string& model);
/**
 * @brief 分割字符串
 * @param str 待分割字符
 * @param key 分割字符
 * @return 分割后的字符
 */
std::vector<std::string> splitStr(const std::string &str,
                                  const std::string &key);

/**
 * @brief make directory when directory is not exist
 *
 * @param directory_path
 * @return 0 for success
 */
int createDirectory(const std::string &directory_path);

int copyFile(const std::string &src, const std::string &dist);

/**
 * @brief 判断文件是否存在
 * @param path_name 文件路径
 * @return 不存在返回false
 */
bool isFileExist(const std::string &path_name);

cv::FileStorage getFileStream(const std::string &src_path,
                              const std::string &dist_root = "");

/**
 * @brief 利用opencv数据流读取参数
 * @param config_reader 配置文件数据流
 * @param param 目标配置参数
 * @return 配置参数值，可直接强转为对应类型
 */
cv::FileNode getNodeParam(cv::FileStorage &config_reader,
                          const std::string &param);

cv::FileNode getNodeParam(cv::FileNode &config_reader,
                          const std::string &param);

template <typename T, typename ConfigType = cv::FileStorage>
T getConfigParam(ConfigType &config_reader, const std::string &key,
                 T default_value) {
  // Check if the key exists and is not empty
  if (config_reader[key].empty()) {
    printf("set default config param: %s\n", key.c_str());
    // throw PerceptionException(PARAM_ERROR, key);
  } else {
    // Use type traits to handle different types
    if constexpr (std::is_same<T, int>::value || std::is_same<T, bool>::value) {
      int config_value = (int)getNodeParam(config_reader, key);
      return static_cast<T>(config_value);
    } else if constexpr (std::is_same<T, double>::value ||
                         std::is_same<T, float>::value) {
      double config_value = (double)getNodeParam(config_reader, key);
      return static_cast<T>(config_value);
    } else if constexpr (std::is_same<T, std::string>::value) {
      return (std::string)getNodeParam(config_reader, key);
    } else if constexpr (std::is_same<T, cv::Mat>::value) {
      cv::Mat config_value;
      getNodeParam(config_reader, key) >> config_value;
      return config_value;
    } else if constexpr (std::is_same<T, std::vector<float>>::value) {
      std::vector<float> config_value;
      getNodeParam(config_reader, key) >> config_value;
      return config_value;
    } else {
      printf("Unsupported type for getConfigParam: %s\n",
                             key.c_str());
    }
  }
}

/**
 * @brief convert timestamp to beijing time
 * @param timestamp millisecond
 * @return converted time for input and runtime now
 */
std::vector<std::string> timestamp2BJT(unsigned long long timestamp);

std::string getCurrentTimeAsString();

int64_t getCurrentTimestamp();

std::pair<int64_t, int64_t> getHeaderTime();


} // namespace base
} // namespace perception

#endif // SWEEPERPERCEPTION_UTIL_HPP
