#ifndef SWEEPERPERCEPTION_TYPEDEFINE_H
#define SWEEPERPERCEPTION_TYPEDEFINE_H

#include <cmath>
#include <Eigen/Core>
#include <Eigen/Geometry>
#include <string>
#include <vector>
#include <map>
#include "Util.h"

namespace perception {
namespace base {
  

struct DistCoeffs {
    float k1;
    float k2;
    float p1;
    float p2;
    float k3;
    float k4;
    float k5;
    float k6;
};
struct CameraIntrinsicParams {
    float fx;
    float fy;
    float cx;
    float cy;
};
struct CameraArgs {
    // 1 fish eye 
    int model; 
    float ground_in_imu;
    int img_h;
    int img_w;
    int camera_h;
    int camera_w;
    DistCoeffs dist_coeffs;                                       ///< 畸变参数
    Eigen::Matrix4f camera2img = Eigen::Matrix4f::Identity();     ///< 相机内参instrinsics
    Eigen::Matrix4f imu2camera = Eigen::Matrix4f::Identity();     ///< imu到相机坐标系的转换矩阵
    Eigen::Matrix4f imu2img = Eigen::Matrix4f::Identity();        ///< imu到image坐标系的转换矩阵,caution: result needs to be normalized by z
};

struct PreprocessArgs{
    int model;
    bool undistort_enable;
    int method;
    double alpha;
    int inter;
    bool resize_enable;
    int resized_w;
    int resized_h;
};

///< Get the parameters for images and lidars
class ConfigParam {
public:
    static cv::FileStorage config_params;
    static std::map<int, PreprocessArgs> preprocess_config;
    static std::map<int, CameraArgs> camera_params;       ///< parameters for camera(origin size/image size/matrix/intrinsic/distortion)
    static std::map<int, Eigen::Matrix4f> lidar2imu;      ///< lidar到imu坐标系的转换矩阵
    static std::vector<int> lidar_index;
    static std::vector<int> camera_index;
    static std::vector<int> camera_undistort_index;
    static std::vector<std::vector<int>> image_shapes;
    static std::vector<std::string> lidar_topic;
    static std::vector<std::string> camera_topic;
    static std::vector<int> blind_singleline_index;
    static std::vector<int> blind_dabai_index;

    static std::vector<double> map_origin;                 ///< 高精地图原点经纬高
    static std::vector<std::vector<std::vector<cv::Point3f>> > map_lines;///< 高精地图
    
    // static std::vector<HdmapStruct> map_structs;///< 高精地图
    static std::vector<std::pair<std::string, std::vector<cv::Point3f>>> map_taffic_lights;     ///< 高精地图红绿灯
    static float imu_height;                               ///< height of imu from ground
    static std::string model_path;                         ///< 模型文件的根路径

    static unsigned long long start_idx;                   ///< only for local playback
    static std::string lidar_map_path;

    static Eigen::Matrix4f imu2map;
    static Eigen::Matrix4f map2imu;
    
    static CarType car_type;

    static void setConfig(const std::string &perception_path,
                          const std::string &models_path,
                          const std::string &calibrate_path,
                          const std::string &vehicle_info_path = "",
                          const std::string &hdmap_path = "",
                          const std::string &lidar_map = "",
                          const std::string &user_map_path = "") {

        lidar_map_path = std::move(lidar_map);
        ///< read parameters from perception config        
        nlohmann::json json_data = getJsonStream(vehicle_info_path,std::string("log/perception/data/"));
        std::string car_type_str = getJsonField(json_data, "product");  
        std::string vehicle_model = getJsonField(json_data, "model");
        car_type = getCarType(car_type_str, vehicle_model);
        std::string config_path;
        ///< 对不同的车辆类型加载不同的配置文件
        switch (car_type)
        {
            case PA:
                printf("cat type : %s is not support.\n", car_type_str.c_str());
                break;
            case PB:
                config_path = *splitStr(perception_path,"PerceptionCfg").begin() + "PerceptionCfg_PB.yaml";
                printf("CAR_TYPE: %s\n", car_type_str.c_str());
                break;
            case PC:
                config_path = *splitStr(perception_path,"PerceptionCfg").begin() + "PerceptionCfg_PC.yaml";
                printf("CAR_TYPE: %s\n", car_type_str.c_str());
                break;
            case PD:
                config_path = *splitStr(perception_path,"PerceptionCfg").begin() + "PerceptionCfg_PD.yaml";
                printf("CAR_TYPE: %s\n", car_type_str.c_str());
                break;
            case PS:
                config_path = *splitStr(perception_path,"PerceptionCfg").begin() + "PerceptionCfg_PS.yaml";
                printf("CAR_TYPE: %s\n", car_type_str.c_str());
                break;
            case T6:
                config_path = *splitStr(perception_path,"PerceptionCfg").begin() + "PerceptionCfg_6T.yaml";
                printf("CAR_TYPE: %s\n", car_type_str.c_str());
                break;
            case NC_V3:
                config_path = *splitStr(perception_path,"PerceptionCfg").begin() + "PerceptionCfg_3T.yaml";
                printf("CAR_TYPE: %s\n", car_type_str.c_str());
                break;
            case YQ_S135_ARES:
                config_path = *splitStr(perception_path,"PerceptionCfg").begin() + "PerceptionCfg_Ares.yaml";
                printf("CAR_TYPE: %s, MODEL: %s\n", car_type_str.c_str(), vehicle_model.c_str());
                break;
            default:
                printf("cat type : %s, model : %s is not support.\n", car_type_str.c_str(), vehicle_model.c_str());
                break;
        }
        printf("config_path: %s\n", config_path.c_str());
        std::cout<< "config_path:"<<config_path<<std::endl;
        cv::FileStorage config_perception = getFileStream(config_path, std::string("log/perception/data/"));
        if (!config_perception.isOpened())
            // throw PerceptionException(CONFIG_ERROR, "Config file: >>> " + config_path + " <<< is not exist!");
        config_params.open(config_path, cv::FileStorage::READ);
        
        getNodeParam(config_perception, "camera.index") >> camera_index;
        getNodeParam(config_perception, "camera.topic") >> camera_topic;
        getNodeParam(config_perception, "lidar.index") >> lidar_index;
        getNodeParam(config_perception, "lidar.topic") >> lidar_topic;
        getNodeParam(config_perception, "camera.initial.index") >> camera_undistort_index;
        getNodeParam(config_perception, "camera.resolution") >> image_shapes;

        getNodeParam(config_perception, "blind.linelaser.index") >> blind_singleline_index;
        getNodeParam(config_perception, "blind.dabai.index") >> blind_dabai_index;
        config_perception.release();
        
    }

    static void setImu2MapMatrix(Eigen::Matrix4f &imu2map){
        imu2map = imu2map;
        map2imu = imu2map.inverse();
    }

    
};


}   // namespace base
}   // namespace perception

#endif  // SWEEPERPERCEPTION_TYPEDEFINE_H
