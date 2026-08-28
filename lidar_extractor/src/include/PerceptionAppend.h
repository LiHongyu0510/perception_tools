#ifndef PERCEPTIONAPPEN_H
#define PERCEPTIONAPPEN_H

#include <vector>
#include <pcl/point_cloud.h>
#include <pcl/point_types.h>
#include <string>
#include <opencv2/opencv.hpp>
#include "common/CommonPublish.h"
#include "common/MSFLPublish.h"
#include "common/hdmap_publish/HdMapPublish.h"
#include "common/routing_publish/RoutingPublish.h"


using namespace PublishData;
namespace PublishData {

struct LidarMsg {
    pcl::PointCloud<pcl::PointXYZI>::Ptr point_cloud;
    unsigned long long timestamp;  //scan start time ms
};

struct CameraMsg {
    cv::Mat image;
    unsigned long long timestamp;
};

struct PerceptionInputData {
    std::map<int, CameraMsg> images;
    std::map<int, LidarMsg> lidars;
    PublishData::Signal traffic_light_groups;//from hdmap
    std::vector<PublishData::MSFLoutput> msfl_outputs;//from MSFL
    double splice_angle;
    std::vector<PublishData::LaneWaypoint> global_routes;
};
}

namespace boost {
namespace serialization {
template<class Archive>
void serialize(Archive & ar, PublishData::PerceptionInputData& perception_input, const unsigned int version) {
    ar & perception_input.images;
    ar & perception_input.lidars;
    ar & perception_input.traffic_light_groups;
    ar & perception_input.msfl_outputs;
    ar & perception_input.splice_angle;
    ar & perception_input.global_routes;
}
}
}

#endif //PERCEPTIONAPPEN_H