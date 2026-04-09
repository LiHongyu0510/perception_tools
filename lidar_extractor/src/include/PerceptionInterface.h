#ifndef PERCEPTION_INTERFACE_H
#define PERCEPTION_INTERFACE_H

#include "PerceptionAppend.h"
#include "PerceptionPublish.h"
namespace perception {

/**
 * @brief 感知模块初始化
 * @param config_perception 感知配置文件路径
 * @param config_calibrate  标定配置文件路径
 * @param utm_origin        utm原点文件路径
 * @param lidar_map         激光雷达点云地图文件路径
 * @param hdmap             高精地图文件路径
 * @return 根据初始化情况返回状态码
 */
    int Initialize(const std::string &config_perception,
                   const std::string &config_calibrate,
                   const std::string &utm_origin,
                   const std::string &lidar_map,
                   const std::string &hdmap);

/**
 * @brief 数据输入
 * @param inputs 感知所需全部数据
 * @return 数据校验状态码
 */
    int SetPerceptionData(PublishData::PerceptionInputData inputs);

/**
 * @brief 获取感知结果
 * @param perception_output 感知结果储存
 * @return 感知未启动返回false，否则阻塞式等待结果输出并返回true
 */
    int GetOutput(PublishData::PerceptionOutput &outputs);

/**
 * @brief 获取感知库版本号
 * @return string类型的版本号
 */
    std::string GetVersion();

/**
 * @brief 释放感知模块资源
 * @return 错误代码
 */
    int Release();

}   //namespace perception

#endif //PERCEPTION_INTERFACE_H