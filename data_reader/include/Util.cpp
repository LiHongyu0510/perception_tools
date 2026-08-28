#include "Util.h"
#include <algorithm>
#include <cctype>
#include <sys/stat.h>
#include <unistd.h>

namespace perception {
namespace base {

using namespace std;


nlohmann::json getJsonStream(const std::string &file_path,const std::string &dist_root) {
  std::ifstream file(file_path);
  if (!file.is_open()) {
      std::cerr << "Error opening file: " << file_path << std::endl;
      // throw PerceptionException(CONFIG_ERROR, file_path + "is not exist!");
  }

  if (!dist_root.empty()) {
    std::vector<std::string> path_name = splitStr(file_path, "/");
    createDirectory(dist_root);
    copyFile(file_path, dist_root + path_name[path_name.size() - 1]);
  }

  try {
      nlohmann::json data;
      file >> data;
      return data;
  } catch (const std::exception &e) {
      std::cerr << "Error parsing JSON: " << e.what() << std::endl;
      // throw PerceptionException(CONFIG_ERROR, "json file parsing error");
  }

}

std::string getJsonField(nlohmann::json &data,std::string field){
  if (data.contains(field)) {
    return data[field].get<std::string>();  // 如果是字符串，用 data[field].get<std::string>()
  } else {
      std::cerr << "Field not found: " << field << std::endl;
      // throw PerceptionException(CONFIG_ERROR, field + "is not exist!");
  }
}


namespace {
std::string trimCopy(const std::string &str) {
  auto first = std::find_if_not(str.begin(), str.end(), [](unsigned char ch) {
    return std::isspace(ch) != 0;
  });
  auto last = std::find_if_not(str.rbegin(), str.rend(), [](unsigned char ch) {
    return std::isspace(ch) != 0;
  }).base();
  return first < last ? std::string(first, last) : std::string();
}
}

CarType getCarType(const std::string& str) {
  const std::string normalized_product = trimCopy(str);
  auto it = product.find(normalized_product);
  return it != product.end() ? it->second : UNKNOWN_CAR;
}

CarType getCarType(const std::string& product, const std::string& model) {
  const std::string normalized_product = trimCopy(product);
  const std::string normalized_model = trimCopy(model);
  auto it = product_model.find({normalized_product, normalized_model});
  if (it != product_model.end()) {
    return it->second;
  }
  return getCarType(normalized_product);
}

/**
 * @brief 分割字符串
 * @param str 待分割字符
 * @param key 分割字符
 * @return 分割后的字符
 */
std::vector<std::string> splitStr(const std::string &str,
                                  const std::string &key) {
  std::vector<std::string> pathes;
  if (str.empty())
    return pathes;
  int pos = str.find(key);
  int oldpos = 0;
  if (pos >= 0) {
    std::string tmp = str.substr(0, pos);
    pathes.push_back(tmp);
  }
  while (1) {
    if (pos < 0)
      break;
    oldpos = pos;
    int newpos = str.find(key, pos + key.length());
    std::string tmp =
        str.substr(pos + key.length(), newpos - pos - key.length());
    pathes.push_back(tmp);
    pos = newpos;
  }
  int tmplen = 0;
  if (!pathes.empty())
    tmplen = pathes.at(pathes.size() - 1).length();
  if (oldpos + tmplen < str.length() - 1) {
    std::string tmp = str.substr(oldpos + key.length());
    pathes.push_back(tmp);
  }
  return pathes;
}

/**
 * @brief make directory when directory is not exist
 *
 * @param directory_path
 * @return 0 for success
 */
int createDirectory(const std::string &directory_path) {
  int len_path = directory_path.length();
  if (len_path > 256) {
    printf("make directory >>> %s <<< failed! dirPathLen is bigger than 256, get %d\n",
                           directory_path.c_str(), len_path);
    return -1;
  }
  char tmp_path[256] = {0};
  for (int i = 0; i < len_path; ++i) {
    tmp_path[i] = directory_path[i];
    if (tmp_path[i] == '\\' || tmp_path[i] == '/') {
      if (access(tmp_path, 0) != 0) {
        int ret = mkdir(tmp_path, S_IRWXU | S_IRWXG | S_IROTH | S_IXOTH);
        if (ret != 0) {
          printf("make directory >>> %s <<< failed!\n",
                                 directory_path.c_str());
          return ret;
        }
      }
    }
  }
  return 0;
}

int copyFile(const std::string &src, const std::string &dist) {
  std::ifstream in;
  std::ofstream out;
  try {
    in.open(src.c_str(), std::ios::binary);
    if (in.fail()) {
      printf("Fail to open the source file: %s\n", src.c_str());
      in.close();
      out.close();
      return 0;
    }
    out.open(dist.c_str(), std::ios::binary);
    if (out.fail()) {
      printf("Fail to create the new file: %s\n", dist.c_str());
      out.close();
      in.close();
      return 0;
    }
    out << in.rdbuf();
    out.close();
    in.close();
    return 1;
  } catch (std::exception &e) {
    out.close();
    in.close();
    printf("copy file failed: %s >> %s\n", src.c_str(), dist.c_str());
    return 0;
  }
}

/**
 * @brief 判断文件是否存在
 * @param path_name 文件路径
 * @return 不存在返回false
 */
bool isFileExist(const std::string &path_name) {
  return 0 == access(path_name.c_str(), F_OK);
}

cv::FileStorage getFileStream(const std::string &src_path,
                              const std::string &dist_root) {
  if (!isFileExist(src_path)) {
    printf("Config file: >>> %s <<< is not exist!\n", src_path.c_str());
    // throw PerceptionException(CONFIG_ERROR, "Config file: >>> " + src_path +
                                                // " <<< is not exist!");
  }
  cv::FileStorage config_reader(src_path, cv::FileStorage::READ);
  if (!config_reader.isOpened()) {
    printf("Config file: >>> %s <<< is not exist!\n", src_path.c_str());
    // throw PerceptionException(CONFIG_ERROR, "Config file: >>> " + src_path +
                                                // " <<< is not exist!");
  }
  if (!dist_root.empty()) {
    std::vector<std::string> path_name = splitStr(src_path, "/");
    createDirectory(dist_root);
    copyFile(src_path, dist_root + path_name[path_name.size() - 1]);
  }
  return config_reader;
}

/**
 * @brief 利用opencv数据流读取参数
 * @param config_reader 配置文件数据流
 * @param param 目标配置参数
 * @return 配置参数值，可直接强转为对应类型
 */
cv::FileNode getNodeParam(cv::FileStorage &config_reader,
                          const std::string &param) {
  if (config_reader[param].empty()) {
    printf("config param is None for : %s\n", param.c_str());
    // throw PerceptionException(PARAM_ERROR, param);
  }
  return config_reader[param];
}

cv::FileNode getNodeParam(cv::FileNode &config_reader,
                          const std::string &param) {
  if (config_reader[param].empty()) {
    printf("config param is None for : %s\n", param.c_str());
    // throw PerceptionException(PARAM_ERROR, param);
  }
  return config_reader[param];
}

/**
 * @brief convert timestamp to beijing time
 * @param timestamp millisecond
 * @return converted time for input and runtime now
 */
std::vector<std::string> timestamp2BJT(unsigned long long timestamp) {
  char myStr[16] = {0};
  time_t cur_t = timestamp / 1000;
  struct tm *t = gmtime(&cur_t);
  t->tm_hour += 8;
  std::string myFormat = "%Y%m%d_%H%M%S";
  strftime(myStr, sizeof(myStr), myFormat.c_str(), t);
  std::string datatime(myStr, 15);

  time_t tt = time(nullptr);
  struct tm *ptm = localtime(&tt);
  strftime(myStr, sizeof(myStr), myFormat.c_str(), ptm);
  std::string runtime(myStr, 15);
  return {datatime, runtime};
}

std::string getCurrentTimeAsString() {
  // 获取当前时间点（UTC）
  auto now = std::chrono::system_clock::now();
  // 转换为time_t，以便使用localtime转换为本地时间
  std::time_t now_c = std::chrono::system_clock::to_time_t(now);

  // 转换为本地时间
  std::tm *local_time = std::localtime(&now_c);

  // 使用stringstream和iomanip来格式化时间
  std::ostringstream oss;
  oss << std::put_time(local_time, "%Y-%m-%d_%H:%M:%S.");

  // 单独处理毫秒部分
  auto duration = now.time_since_epoch();
  auto millis =
      std::chrono::duration_cast<std::chrono::milliseconds>(duration) % 1000;
  oss << std::setfill('0') << std::setw(3) << millis.count();

  return oss.str();
}

int64_t getCurrentTimestamp() {
  auto now = std::chrono::system_clock::now();
  auto duration = now.time_since_epoch();
  auto millis = std::chrono::duration_cast<std::chrono::milliseconds>(duration);
  return millis.count();
}

std::pair<int64_t, int64_t> getHeaderTime() {
  auto now = std::chrono::system_clock::now();
  auto duration = now.time_since_epoch(); //以纳秒为单位
  auto seconds = std::chrono::duration_cast<std::chrono::seconds>(duration);
  auto nanos = duration - seconds;
  auto millis = std::chrono::duration_cast<std::chrono::milliseconds>(duration);
  return std::pair<int64_t, int64_t>(seconds.count(), nanos.count());
}


} // namespace base
} // namespace perception
