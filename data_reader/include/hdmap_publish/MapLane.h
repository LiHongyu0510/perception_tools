#ifndef MAP_LANE_H_
#define MAP_LANE_H_

#include <vector>

#include "../CommonPublish.h"
#include "MapGeometry.h"

namespace PublishData {

struct LaneBoundaryType {
  enum Type {
    UNKNOWN = 0,
    DOTTED_YELLOW,
    DOTTED_WHITE,
    SOLID_YELLOW,
    SOLID_WHITE,
    DOUBLE_YELLOW,
    SOLID_DOTTED_WHITE,
    CURB
  };
  // Offset relative to the starting point of boundary
  double s = 0.0;
  // support multiple types
  std::vector<Type> types;
};

struct LaneBoundary {
  Curve curve;

  double length = 0.0;
  // indicate whether the lane boundary exists in real world
  bool is_virtual = false;
  // in ascending order of s
  std::vector<LaneBoundaryType> boundary_type;
};

// Association between central point to closest boundary.
struct LaneSampleAssociation {
  double s = 0.0;
  double width = 0.0;
};

struct TaskInfo{
    double start_s;  // position (s-coordinate)
    double end_s;    // position (s-coordinate)
    Id id;      // task_type id
    double slope;    //
    double min_z;
};


struct LaneTask {
  std::vector<TaskInfo> slope_task;
  std::vector<TaskInfo> winding_task;
  std::vector<TaskInfo> low_obs_task;
  std::vector<TaskInfo> drop_task;
  std::vector<TaskInfo> high_edge_task;
};

// A lane is part of a roadway, that is designated for use by a single line of
// vehicles.
// Most public roads (include highways) have more than two lanes.
struct Lane {
  Id id;

  // Central lane as reference trajectory, not necessary to be the geometry
  // central.
  Curve central_curve;

  // Lane boundary curve.
  LaneBoundary left_boundary;
  LaneBoundary right_boundary;

  // in meters.
  double length = 0.0;

  // Speed limit of the lane, in meters per second.
  double speed_limit = 0.0;

  std::vector<Id> overlap_id;

  // All lanes can be driving into (or from).
  std::vector<Id> predecessor_id;
  std::vector<Id> successor_id;

  // Neighbor lanes on the same direction.
  std::vector<Id> left_neighbor_forward_lane_id;
  std::vector<Id> right_neighbor_forward_lane_id;

  enum LaneType {
    NONE,
    CITY_DRIVING,
    BIKING,
    SIDEWALK,
    PARKING,
    SHOULDER  //emergency lane
  };

   LaneType type = LaneType::NONE;

   enum LaneTurn {
     NO_TURN,
     LEFT_TURN,
     RIGHT_TURN,
     U_TURN
   };
   LaneTurn turn = LaneTurn::NO_TURN;

  std::vector<Id> left_neighbor_reverse_lane_id;
  std::vector<Id> right_neighbor_reverse_lane_id;

  Id junction_id;

  // Association between central point to closest boundary.
  std::vector<LaneSampleAssociation>left_sample;
  std::vector<LaneSampleAssociation> right_sample;

  enum LaneDirection {
    FORWARD = 1,
    BACKWARD,
    BIDIRECTION
  };
  LaneDirection direction = LaneDirection::FORWARD;

  // Association between central point to closest road boundary.
  std::vector<LaneSampleAssociation> left_road_sample;
  std::vector<LaneSampleAssociation> right_road_sample;

  std::vector<Id> self_reverse_lane_id ;
  LaneTask task_info;
  bool is_rules = true;
};

}  // namespace PublishData


namespace boost {
namespace serialization {

template<class Archive>
void serialize(Archive & ar, PublishData::LaneBoundaryType &type,
            const unsigned int version) {
    ar & type.s;
    ar & type.types;
}

template<class Archive>
void serialize(Archive & ar, PublishData::TaskInfo &task_info,
            const unsigned int version) {
    ar & task_info.start_s;
    ar & task_info.end_s;
    ar & task_info.id;
    ar & task_info.slope;
    ar & task_info.min_z;
}

template<class Archive>
void serialize(Archive & ar, PublishData::LaneTask &lane_task,
            const unsigned int version) {
    ar & lane_task.slope_task;
    ar & lane_task.low_obs_task;
    ar & lane_task.winding_task;
    ar & lane_task.drop_task;
    ar & lane_task.high_edge_task;
}

template<class Archive>
void serialize(Archive & ar, PublishData::LaneBoundary &laneBoundary,
            const unsigned int version) {
    ar & laneBoundary.curve;
    ar & laneBoundary.length;
    ar & laneBoundary.is_virtual;
    ar & laneBoundary.boundary_type;
}

template<class Archive>
void serialize(Archive & ar, PublishData::LaneSampleAssociation &laneSamAss,
            const unsigned int version) {
    ar & laneSamAss.s;
    ar & laneSamAss.width;
}



template<class Archive>
void serialize(Archive & ar, PublishData::Lane &lane,
            const unsigned int version) {
    ar & lane.id;
    ar & lane.central_curve;
    ar & lane.left_boundary;
    ar & lane.right_boundary;
    ar & lane.length;
    ar & lane.speed_limit;
    ar & lane.overlap_id;
    ar & lane.predecessor_id;
    ar & lane.successor_id;
    ar & lane.left_neighbor_forward_lane_id;
    ar & lane.right_neighbor_forward_lane_id;
    ar & lane.type;
    ar & lane.turn;
    ar & lane.left_neighbor_reverse_lane_id;
    ar & lane.right_neighbor_reverse_lane_id;
    ar & lane.junction_id;
    ar & lane.left_sample;
    ar & lane.right_sample;
    ar & lane.direction;
    ar & lane.left_road_sample;
    ar & lane.right_road_sample;
    ar & lane.self_reverse_lane_id;
    ar & lane.is_rules;
    ar & lane.task_info;
}

}
}

#endif // MAP_LANE_H_

