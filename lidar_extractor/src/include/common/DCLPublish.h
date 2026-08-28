#ifndef DCLPUBLISH_H
#define DCLPUBLISH_H

#include <opencv2/opencv.hpp>
#include <pcl/point_cloud.h>
#include <pcl/point_types.h>

namespace PublishData {
//==== DCL: input ====//

struct CameraData {
    cv::Mat image;
    double time_stamp;      //开始曝光时刻  单位：s
    double expose_duration; //曝光持续时间 单位：s
    int camera_id;          //相机编号
};

struct LidarData {
    pcl::PointCloud<pcl::PointXYZI> pointcloud;
    double time_stamp; //扫描开始时刻 单位：s
    float start_angle; //扫描开始时刻的扫描角度 [0~360] deg
    float end_angle;   //扫描结束的角度 [0~360] deg
    int lidar_id;      //激光雷达编号
};

//==== DCL: output ====//
/* -- NULL -- */

}

#endif // DCLPUBLISH_H
