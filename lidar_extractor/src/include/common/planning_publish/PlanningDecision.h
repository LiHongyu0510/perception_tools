#ifndef PLANNING_DECISION_H_
#define PLANNING_DECISION_H_

#include <vector>

#include "../CommonPublish.h"
#include "../routing_publish/RoutingCommon.h"

namespace PublishData {

struct TargetLane {
  std::string id;
  double start_s = 0.0;      // in meters
  double end_s = 0.0;        // in meters
  double speed_limit = 0.0;  // in m/s
};

struct ObjectIgnore {
  std::string reason;
  SLPoint sl_point;
  std::string obs_id;
};

enum StopReasonCode {
  STOP_REASON_HEAD_VEHICLE = 1,
  STOP_REASON_DESTINATION = 2,
  STOP_REASON_PEDESTRIAN = 3,
  STOP_REASON_OBSTACLE = 4,
  STOP_REASON_PREPARKING = 5,
  STOP_REASON_SIGNAL = 100,  // only for red signal
  STOP_REASON_STOP_SIGN = 101,
  STOP_REASON_YIELD_SIGN = 102,
  STOP_REASON_CLEAR_ZONE = 103,
  STOP_REASON_CROSSWALK = 104,
  STOP_REASON_CREEPER = 105,
  STOP_REASON_REFERENCE_END = 106,  // end of the reference_line
  STOP_REASON_YELLOW_SIGNAL = 107,  // yellow signal
  STOP_REASON_PULL_OVER = 108,      // pull over
  STOP_REASON_SIDEPASS_SAFETY = 109,
  STOP_REASON_PRE_OPEN_SPACE_STOP = 200,
  STOP_REASON_LANE_CHANGE_URGENCY = 201,
  STOP_REASON_EMERGENCY = 202
};

struct ObjectStop {
  StopReasonCode reason_code ;
  double distance_s = 0.0;  // in meters
  // When stopped, the front center of vehicle should be at this point.
  Point3D stop_point_xyz; // map coordinate
  // When stopped, the heading of the vehicle should be stop_heading.
  double stop_heading = 0.0;
  std::vector<std::string> wait_for_obstacle ;
};

// dodge the obstacle in lateral direction when driving
struct ObjectNudge {
  enum Type {
    LEFT_NUDGE = 1,   // drive from the left side of the obstacle
    RIGHT_NUDGE = 2,  // drive from the right side of the obstacle
    NO_NUDGE = 3     // No nudge is set.
  };
  Type type ;
  // minimum lateral distance in meters. positive if type ;//LEFT_NUDGE
  // negative if type ;//RIGHT_NUDGE
  double distance_l = 0.0;
};

struct ObjectYield {
  double distance_s = 0.0;  // minimum longitudinal distance in meters
  Point3D fence_point_xyz; // map coordinate
  double fence_heading = 0.0;
  double time_buffer = 0.0;  // minimum time buffer required after the
                                    // obstacle reaches the intersect point.
};

struct ObjectFollow {
  double distance_s = 0.0;  // minimum longitudinal distance in meters
  Point3D fence_point_xyz; // map coordinate
  double fence_heading = 0.0;
};

struct ObjectOvertake {
  double distance_s = 0.0;  // minimum longitudinal distance in meters
  Point3D fence_point_xyz; // map coordinate
  double fence_heading = 0.0;
  double time_buffer = 0.0;  // minimum time buffer required before the
                                    // obstacle reaches the intersect point.
};

struct ObjectSidePass {
  enum Type {
    LEFT = 1,
    RIGHT = 2
  };
  Type type ;
};

// unified object decision while estop
struct ObjectAvoid {
};

struct ObjectStatic {
};

struct ObjectDynamic {
};

struct ObjectMotionType {
  struct OneofMotionTag {
    ObjectStatic obj_static ;
    ObjectDynamic obj_dynamic ;
  };
};

struct ObjectDecisionType {
  enum DecisionType{
    Avoid= 0,
    Ignore  = 1,
    Overtake = 100,
    Nudge = 200,
    Follow= 300,
    Yield = 400,
    Stop  = 500
  };
  DecisionType type = Avoid;
  ObjectIgnore ignore;
  ObjectStop stop;
  ObjectFollow follow;
  ObjectYield yield;
  ObjectOvertake overtake;
  ObjectNudge nudge;
  ObjectAvoid avoid;

};

struct ObjectStatus {
  ObjectMotionType motion_type ;
  ObjectDecisionType decision_type ;
};

struct ObjectDecision {
  std::string id ;
  int32_t perception_id = 0;
  std::vector<ObjectDecisionType> object_decision ;
};

struct ObjectDecisions {
  std::vector<ObjectDecision> decision ;
};

struct MainStop {
  StopReasonCode reason_code ;
  std::string reason ;
  // When stopped, the front center of vehicle should be at this point.
  Point3D stop_point_xyz;
  // When stopped, the heading of the vehicle should be stop_heading.
  double stop_heading ;
  ChangeLaneType change_lane_type ;
};

struct EmergencyStopHardBrake {
};

struct EmergencyStopCruiseToStop {
};

struct MainEmergencyStop {
  // Unexpected event happened, human driver is required to take over
  enum ReasonCode {
    ESTOP_REASON_INTERNAL_ERR = 1,
    ESTOP_REASON_COLLISION = 2,
    ESTOP_REASON_ST_FIND_PATH = 3,
    ESTOP_REASON_ST_MAKE_DECISION = 4,
    ESTOP_REASON_SENSOR_ERROR = 5
  };
  ReasonCode reason_code ;
  std::string reason ;
  struct Task{
    EmergencyStopHardBrake hard_brake ;         // hard brake
    EmergencyStopCruiseToStop cruise_to_stop ;  // cruise to stop
  };
  Task oneof_task;
};

struct MainCruise {
  // cruise current lane
  ChangeLaneType change_lane_type;
};

// This struct is deprecated
struct MainChangeLane {
  enum Type {
    LEFT = 1,
    RIGHT = 2
  };
  Type type ;
  std::vector<TargetLane> default_lane;
  MainStop default_lane_stop;
  MainStop target_lane_stop;
};

struct MainMissionComplete {
  // arrived at routing destination
  // When stopped, the front center of vehicle should be at this point.
  Point3D stop_point_xyz; // map coordinate
  // When stopped, the heading of the vehicle should be stop_heading.
  double stop_heading = 0.0;
};

struct MainNotReady {
  // decision system is not ready.
  // e.g. wait for routing data.
  std::string reason;
};

struct MainParking {
  enum ParkingStatus {
  // TODO(QiL): implement and expand to more enums
     IN_PARKING = 1,
  };
  ParkingStatus status;
};

struct MainDecision {
  struct Task {
    MainCruise cruise ;
    MainStop stop ;
    MainEmergencyStop estop ;
    MainChangeLane change_lane ;
    MainMissionComplete mission_complete ;
    MainNotReady not_ready ;
    MainParking parking ;
  };
  enum TaskType{
    NONE_MAIN_TASK = 0,
    MAIN_CRUISE,
    MAIN_STOP,
    MAIN_EMERGENCY_STOP,
    MAIN_CHANGE_LANE,
    MAIN_MISSIION_COMPLETE,
    MAIN_NOT_READY,
    MAIN_PARKING

  };
  TaskType task_type;
  Task oneof_task;
  std::vector<TargetLane> target_lane;
};

struct DecisionResult {
  MainDecision main_decision ;
  ObjectDecisions object_decision ;
  VehicleSignal vehicle_signal ;
};

}// namespace PublishData


namespace boost {
namespace serialization {

template<class Archive>
void serialize(Archive & ar, PublishData::TargetLane& targetLane, const unsigned int version) {
    ar & targetLane.id;
    ar & targetLane.start_s;
    ar & targetLane.end_s;
    ar & targetLane.speed_limit;
}

template<class Archive>
void serialize(Archive & ar, PublishData::ObjectIgnore& objIgnore, const unsigned int version) {
    ar & objIgnore.reason;
    ar & objIgnore.sl_point;
    ar & objIgnore.obs_id;
}

template<class Archive>
void serialize(Archive & ar, PublishData::ObjectStop& objStop, const unsigned int version) {
    ar & objStop.reason_code;
    ar & objStop.distance_s;
    ar & objStop.stop_point_xyz;
    ar & objStop.stop_heading;
    ar & objStop.wait_for_obstacle;
}

template<class Archive>
void serialize(Archive & ar, PublishData::ObjectNudge& objNudge, const unsigned int version) {
    ar & objNudge.type;
    ar & objNudge.distance_l;
}

template<class Archive>
void serialize(Archive & ar, PublishData::ObjectYield& objYield, const unsigned int version) {
    ar & objYield.distance_s;
    ar & objYield.fence_point_xyz;
    ar & objYield.fence_heading;
    ar & objYield.time_buffer;
}

template<class Archive>
void serialize(Archive & ar, PublishData::ObjectFollow& objFollow, const unsigned int version) {
    ar & objFollow.distance_s;
    ar & objFollow.fence_point_xyz;
    ar & objFollow.fence_heading;
}

template<class Archive>
void serialize(Archive & ar, PublishData::ObjectOvertake& objOvertake, const unsigned int version) {
    ar & objOvertake.distance_s;
    ar & objOvertake.fence_point_xyz;
    ar & objOvertake.fence_heading;
    ar & objOvertake.time_buffer;
}

template<class Archive>
void serialize(Archive & ar, PublishData::ObjectSidePass& objSidePass, const unsigned int version) {
    ar & objSidePass.type;
}

template<class Archive>
void serialize(Archive & ar, PublishData::ObjectAvoid& objAvoid, const unsigned int version) {
}

template<class Archive>
void serialize(Archive & ar, PublishData::ObjectStatic& objStatic, const unsigned int version) {
}

template<class Archive>
void serialize(Archive & ar, PublishData::ObjectDynamic& objDynamic, const unsigned int version) {
}

template<class Archive>
void serialize(Archive & ar, PublishData::ObjectMotionType& objMotionType, const unsigned int version) {
}

template<class Archive>
void serialize(Archive & ar, PublishData::ObjectMotionType::OneofMotionTag& tag, const unsigned int version) {
    ar & tag.obj_static;
    ar & tag.obj_dynamic;
}

template<class Archive>
void serialize(Archive & ar, PublishData::ObjectDecisionType& objDecType, const unsigned int version) {
    ar & objDecType.type;
    ar & objDecType.ignore;
    ar & objDecType.stop;
    ar & objDecType.follow;
    ar & objDecType.yield;
    ar & objDecType.overtake;
    ar & objDecType.nudge;
    ar & objDecType.avoid;
}

template<class Archive>
void serialize(Archive & ar, PublishData::ObjectStatus& status, const unsigned int version) {
    ar & status.motion_type;
    ar & status.decision_type;
}

template<class Archive>
void serialize(Archive & ar, PublishData::ObjectDecision& objDec, const unsigned int version) {
    ar & objDec.id;
    ar & objDec.perception_id;
    ar & objDec.object_decision;
}

template<class Archive>
void serialize(Archive & ar, PublishData::ObjectDecisions& objDecS, const unsigned int version) {
    ar & objDecS.decision;
}

template<class Archive>
void serialize(Archive & ar, PublishData::MainStop& stop, const unsigned int version) {
    ar & stop.reason_code;
    ar & stop.reason;
    ar & stop.stop_point_xyz;
    ar & stop.stop_heading;
    ar & stop.change_lane_type;
}
template<class Archive>
void serialize(Archive & ar, PublishData::EmergencyStopHardBrake& eStopBrake, const unsigned int version) {
}

template<class Archive>
void serialize(Archive & ar, PublishData::EmergencyStopCruiseToStop& eStopoCru, const unsigned int version) {
}

template<class Archive>
void serialize(Archive & ar, PublishData::MainEmergencyStop& stop, const unsigned int version) {
    ar & stop.reason_code;
    ar & stop.reason;
    ar & stop.oneof_task;
}

template<class Archive>
void serialize(Archive & ar, PublishData::MainEmergencyStop::Task& task, const unsigned int version) {
    ar & task.hard_brake;
    ar & task.cruise_to_stop;
}

template<class Archive>
void serialize(Archive & ar, PublishData::MainCruise& cruise, const unsigned int version) {
    ar & cruise.change_lane_type;
}

template<class Archive>
void serialize(Archive & ar, PublishData::MainChangeLane& lane, const unsigned int version) {
    ar & lane.type;
    ar & lane.default_lane;
    ar & lane.default_lane_stop;
    ar & lane.target_lane_stop;
}

template<class Archive>
void serialize(Archive & ar, PublishData::MainMissionComplete& missCom, const unsigned int version) {
    ar & missCom.stop_point_xyz;
    ar & missCom.stop_heading;
}

template<class Archive>
void serialize(Archive & ar, PublishData::MainNotReady& notReady, const unsigned int version) {
    ar & notReady.reason;
}

template<class Archive>
void serialize(Archive & ar, PublishData::MainParking& parking, const unsigned int version) {
    ar & parking.status;
}

template<class Archive>
void serialize(Archive & ar, PublishData::MainDecision& decision, const unsigned int version) {
    ar & decision.task_type;
    ar & decision.oneof_task;
    ar & decision.target_lane;
}

template<class Archive>
void serialize(Archive & ar, PublishData::MainDecision::Task& task, const unsigned int version) {
    ar & task.cruise;
    ar & task.stop;
    ar & task.estop;
    ar & task.change_lane;
    ar & task.mission_complete;
    ar & task.not_ready;
    ar & task.parking;
}

template<class Archive>
void serialize(Archive & ar, PublishData::DecisionResult& decisionRet, const unsigned int version) {
    ar & decisionRet.main_decision;
    ar & decisionRet.object_decision;
    ar & decisionRet.vehicle_signal;
}

}// end of serializations
}// end of boost

#endif // PLANNING_DECISION_H_
