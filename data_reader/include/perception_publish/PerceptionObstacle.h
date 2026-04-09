#ifndef PERCEPTION_OBSTACLE_H_
#define PERCEPTION_OBSTACLE_H_

#include <vector>

#include "include/CommonPublish.h"
#include "include/perception_publish/TrafficLightDetection.h"

namespace PublishData {

// Automotive Tail Lamp
struct LightStatus {
   double brake_visible = 0.0;
   double brake_switch_on = 0.0;
   double left_turn_visible = 0.0;
   double left_turn_switch_on = 0.0;
   double right_turn_visible = 0.0;
   double right_turn_switch_on = 0.0;
};

enum SourceOfPerceptionType {
  SOURCE_UNKNOWN = 0,
  SOURCE_MULTI_SENSOR_FUSION,
  SOURCE_VISION,
  SOURCE_LIDAR,
  SOURCE_RADAR,
  SOURCE_INFRARED_RAY
};

enum PerceptionType {
  TYPE_UNKNOWN = 0, // 0.未知物体
  UNKNOWN_MOVABLE, // 1.未知移动物体
  UNKNOWN_UNMOVABLE, // 2.未知不可移动物体
  CAR, // 3.小汽车
  VAN, // 4.厢式货车
  TRUCK, // 5.卡车
  BUS, // 6.巴士
  CYCLIST, // 7.自行车
  MOTORCYCLIST, // 8.摩托车
  TRICYCLIST, // 9.三轮车
  PEDESTRIAN, // 10.行人
  TRAFFICCONE, // 11.交通锥
  SPEED_BUMP,// 12.减速带
  UNCOVERED_SEWER,//13.未填充的下水道
  UNCOVERED_PIPE,//14.裸漏在路面的水管
  UNCOVERED_CABLE,//15..裸漏在路面的电缆
  BULGE_OBJECT,//16.凸出路面的砖块、石头、井盖等车辆要绕行的物体
  FLEXIBLE_PLANT,//17.花草树叶等可变形的植物
  UNFLEXIBLE_PLANT,//18.树枝、树干等不可变形植物
  TRASHCAN, //19.垃圾箱
  RIDER, //20
  ANIMAL, //21
  TRAFFIC_LIGHT_TYPE, //22
  TRAFFIC_SIGN, //23
  BARRIER //24
};

struct PerceptionObstacle {
  int32_t id = 0;  // obstacle ID.

  // obstacle position in the world coordinate system.
  PointENU position_utm;
  // obstacle position in the map coordinates
  Point3D position_xyz;
  // obstacle position in the vehicle coordinate system
  Point3D position_body;

  // orthogonal distance between obstacle lowest point and ground plane
  double height_above_ground = 0.0;

  // Size of obstacle bounding box.
  double length = 0.0;  // obstacle length.
  double width = 0.0;   // obstacle width.
  double height = 0.0;  // obstacle height.

  // obstacle corner points
  std::vector<PointENU> polygon_point_utm; // utm coordinates
  std::vector<Point3D> polygon_point_xyz;  // map coordinates
  std::vector<Point3D> polygon_point_body; // vehicle coordinates

  // heading in the world coordinate system
  // The angle between the heading of obstalce and the X-axis of the world
  // coordinate system, positive to the left, in radian
  double theta = 0.0;

  // obstacle velocity in the world coordinate system.
  Point3D velocity; 
  Point3D acceleration;  // obstacle acceleration

  PerceptionType type = PerceptionType::TYPE_UNKNOWN;         // obstacle type
  SourceOfPerceptionType type_source = SourceOfPerceptionType::SOURCE_UNKNOWN;
  
  uint64_t timestamp = 0;  // GPS time in ms.

  // duration of an obstacle since detection in s.
  double tracking_time = 0.0;

  double confidence = 0.0;
  double velocity_confidence = 0.0;
  // double acceleration_confidence = 0.0;

  enum ConfidenceType {
    CONFIDENCE_UNKNOWN = 0,
    CONFIDENCE_DL = 1, // 深度学习
    CONFIDENCE_RADAR = 2 // 毫米波雷达
  };
  ConfidenceType obstacle_confidence_type = CONFIDENCE_UNKNOWN;
  ConfidenceType velocity_confidence_type = CONFIDENCE_UNKNOWN;

  // position covariance which is a row-majored 3x3 matrix
  std::vector<double> position_covariance;
  // velocity covariance which is a row-majored 3x3 matrix
  std::vector<double> velocity_covariance;
  // acceleration covariance which is a row-majored 3x3 matrix
  std::vector<double> acceleration_covariance;

  PointENU anchor_point_utm; // utm coordinates
  Point3D anchor_point_xyz;  // map coordinates
  Point3D anchor_point_body; // vehicle coordinates
  
  LightStatus light_status;

  size_t CalculateMemorySize() const {
      size_t size = 0;

      size += sizeof(id);
      size += sizeof(position_utm);
      size += sizeof(position_xyz);
      size += sizeof(position_body);
      size += sizeof(height_above_ground);
      size += sizeof(length);
      size += sizeof(width);
      size += sizeof(height);
      size += sizeof(theta);
      size += sizeof(velocity);
      size += sizeof(acceleration);
      size += sizeof(type);
      size += sizeof(type_source);
      size += sizeof(timestamp);
      size += sizeof(tracking_time);
      size += sizeof(confidence);
      size += sizeof(velocity_confidence);
      size += sizeof(obstacle_confidence_type);
      size += sizeof(velocity_confidence_type);
      size += sizeof(anchor_point_utm);
      size += sizeof(anchor_point_xyz);
      size += sizeof(anchor_point_body);
      size += sizeof(light_status);
      size += sizeof(pitch);


      size += sizeof(polygon_point_utm) + (polygon_point_utm.capacity() * sizeof(PointENU));
      size += sizeof(polygon_point_xyz) + (polygon_point_xyz.capacity() * sizeof(Point3D));
      size += sizeof(polygon_point_body) + (polygon_point_body.capacity() * sizeof(Point3D));
      size += sizeof(position_covariance) + (position_covariance.capacity() * sizeof(double));
      size += sizeof(velocity_covariance) + (velocity_covariance.capacity() * sizeof(double));
      size += sizeof(acceleration_covariance) + (acceleration_covariance.capacity() * sizeof(double));
      return size;
  }
  double pitch = 0.0;

};

// struct LaneMarker {
//   LaneBoundaryType::Type lane_type = LaneBoundaryType::Type::UNKNOWN;
//   double quality = 0.0; // range ;// [0,1]; 1 ;// the best quality
//   int32_t model_degree = 0;

//   // equation X ;// c3 * Z^3 + c2 * Z^2 + c1 * Z + c0
//   double c0_position = 0.0;
//   double c1_heading_angle = 0.0;
//   double c2_curvature = 0.0;
//   double c3_curvature_derivative = 0.0;
//   double view_range = 0.0;
//   double longitude_start = 0.0;
//   double longitude_end = 0.0;
// };

// struct LaneMarkers {
//    LaneMarker left_lane_marker;
//    LaneMarker right_lane_marker;
//    std::vector<LaneMarker> next_left_lane_marker;
//    std::vector<LaneMarker> next_right_lane_marker;
// };

struct PerceptionObstacles {
  std::vector<PerceptionObstacle> perception_obstacle; // An array of obstacles
  int32_t perception_obstacles_num = 0;
  Header header; // Header
  // LaneMarkers lane_marker;
};

} // namesapce PublishData

namespace boost {
namespace serialization {

template<class Archive>
void serialize(Archive & ar, PublishData::LightStatus & status,
                const unsigned int version) {
    ar & status.brake_visible;
    ar & status.brake_switch_on;
    ar & status.left_turn_visible;
    ar & status.left_turn_switch_on;
    ar & status.right_turn_visible;
    ar & status.right_turn_switch_on;
}

template<class Archive>
void serialize(Archive & ar, PublishData::PerceptionObstacle & perObstacle,
                const unsigned int version) {
    ar & perObstacle.id;
    ar & perObstacle.position_utm;
    ar & perObstacle.position_xyz;
    ar & perObstacle.position_body;
    ar & perObstacle.height_above_ground;
    ar & perObstacle.length;
    ar & perObstacle.width;
    ar & perObstacle.height;
    ar & perObstacle.polygon_point_utm;
    ar & perObstacle.polygon_point_xyz;
    ar & perObstacle.polygon_point_body;
    ar & perObstacle.theta;
    ar & perObstacle.velocity;
    ar & perObstacle.acceleration;
    ar & perObstacle.type;
    ar & perObstacle.type_source;
    ar & perObstacle.timestamp;
    ar & perObstacle.tracking_time;
    ar & perObstacle.confidence;
    ar & perObstacle.velocity_confidence;
    ar & perObstacle.obstacle_confidence_type;
    ar & perObstacle.velocity_confidence_type;
    ar & perObstacle.position_covariance;
    ar & perObstacle.velocity_covariance;
    ar & perObstacle.acceleration_covariance;
    ar & perObstacle.anchor_point_utm;
    ar & perObstacle.anchor_point_xyz;
    ar & perObstacle.anchor_point_body;
    ar & perObstacle.light_status;  
    ar & perObstacle.pitch;  

}

// template<class Archive>
// void serialize(Archive & ar, PublishData::LaneMarker & lane_marker, const unsigned int version) {
//     ar & lane_marker.lane_type;
//     ar & lane_marker.quality;
//     ar & lane_marker.model_degree;
//     ar & lane_marker.c0_position;
//     ar & lane_marker.c1_heading_angle;
//     ar & lane_marker.c2_curvature;
//     ar & lane_marker.c3_curvature_derivative;
//     ar & lane_marker.view_range;
//     ar & lane_marker.longitude_start;
//     ar & lane_marker.longitude_end;
// }

// template<class Archive>
// void serialize(Archive & ar, PublishData::LaneMarkers & lane_markers,
//                 const unsigned int version) {
//     ar & lane_markers.left_lane_marker;
//     ar & lane_markers.right_lane_marker;
//     ar & lane_markers.next_left_lane_marker;
//     ar & lane_markers.next_right_lane_marker;
// }

template<class Archive>
void serialize(Archive & ar, PublishData::PerceptionObstacles & perObs,
                const unsigned int version) {
    ar & perObs.perception_obstacle;
    ar & perObs.perception_obstacles_num;
    ar & perObs.header;
    // ar & perObs.lane_marker;
}

}
}
#endif // PERCEPTION_OBSTACLE_H_