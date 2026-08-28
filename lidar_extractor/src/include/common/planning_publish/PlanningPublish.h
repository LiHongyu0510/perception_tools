#ifndef PLANNING_PUBLISH_H_
#define PLANNING_PUBLISH_H_

#include <vector>
#include <string>

#include "../CommonPublish.h"
#include "../hdmap_publish/MapGeometry.h"
#include "../ChassisPublish.h"
#include "./PlanningDecision.h"

namespace PublishData {

struct SweeperSignal{
    DeviceAction front_brush = MOVE_NONE;
    double front_brush_speed = 0.0;
    DeviceAction behind_brush  = MOVE_NONE;
    double behind_brush_speed = 0.0;
    double fan_Hz = 0.0;
    double water_rate;
    bool shaker_state = false;
    DeviceAction container_state = MOVE_NONE;
};

struct ADCSignals {
  enum SignalType {
    LEFT_TURN = 1,
    RIGHT_TURN ,
    LOW_BEAM_LIGHT ,
    HIGH_BEAM_LIGHT ,
    FOG_LIGHT ,
    EMERGENCY_LIGHT,
    HORN 
  };
  std::vector<SignalType> signal ;//1;
};

struct EStop {
  // is_estop = true when emergency stop is required
  bool is_estop = false;
  std::string reason ;
};

struct TaskStats {
  std::string name;
  double time_ms = 0.0;
};

struct LatencyStats {
  double total_time_ms = 0.0;
  std::vector<TaskStats> task_stats;
  double init_frame_time_ms = 0.0;
};

enum RightOfWayStatus {
  UNPROTECTED = 0,
  PROTECTED
};

struct CriticalRegion { // the region where planning cares most
  std::vector<Polygon> region;
};

enum TrajectoryType {
  UNKNOWN = 0,
  NORMAL,
  PATH_FALLBACK,
  SPEED_FALLBACK
};
struct RSSInfo {
  bool is_rss_safe = true;
  double cur_dist_lon = 0.0;
  double rss_safe_dist_lon = 0.0;
  double acc_lon_range_minimum = 0.0;
  double acc_lon_range_maximum = 0.0;
  double acc_lat_left_range_minimum = 0.0;
  double acc_lat_left_range_maximum = 0.0;
  double acc_lat_right_range_minimum  = 0.0;
  double acc_lat_right_range_maximum = 0.0;
};

struct HybridAStartResult {
  std::vector<double> x;
  std::vector<double> y;
  std::vector<double> phi;
  std::vector<double> v;
  std::vector<double> a;
  std::vector<double> steer;
  std::vector<double> accumulated_s;
  std::vector<bool> gear;
  bool update_result = false;
};

struct PbTrajectory {

  Header header;
  PointLLH map_origin_point;
  std::vector<TrajectoryPoint> trajectory_point;
  EStop estop;
  ADCSignals adc_signals;
  SweeperSignal sweeper_signals;
  std::vector<PathPoint> path_point;
  GearPosition gear;
  DecisionResult decision;
  RightOfWayStatus right_of_way_status;
  bool has_right_of_way_status = false;
  std::vector<Id> lane_id; // lane id along reference line
  CriticalRegion critical_region;
  TrajectoryType trajectory_type = UNKNOWN;
  RSSInfo rss_info; // output related to RSS
  HybridAStartResult search_result;
  std::vector<PublishData::Point3D> iterator_smooth_result;
  std::vector<PublishData::Point3D> reference_line;
  std::vector<PublishData::Point3D> left_boundary;
  std::vector<PublishData::Point3D> right_boundary;
  ValetParkingStage valet_parking_stage;
};



}  // namespace PublishData


namespace boost {
namespace serialization {

template<class Archive>
void serialize(Archive & ar, PublishData::SweeperSignal& sweeper_signal, const unsigned int version) {
    ar & sweeper_signal.front_brush;
    ar & sweeper_signal.front_brush_speed;
    ar & sweeper_signal.behind_brush;
    ar & sweeper_signal.behind_brush_speed;
    ar & sweeper_signal.fan_Hz;
    ar & sweeper_signal.water_rate;
    ar & sweeper_signal.shaker_state;
    ar & sweeper_signal.container_state;
}

template<class Archive>
void serialize(Archive & ar, PublishData::ADCSignals& adc_signal, const unsigned int version) {
ar & adc_signal.signal;
}

template<class Archive>
void serialize(Archive & ar, PublishData::EStop &estop, const unsigned int version) {
    ar & estop.is_estop;
    ar & estop.reason;
}

template<class Archive>
void serialize(Archive & ar, PublishData::TaskStats &taskStats, const unsigned int version) {
    ar & taskStats.name;
    ar & taskStats.time_ms;
}

template<class Archive>
void serialize(Archive & ar, PublishData::LatencyStats &latencyStats, const unsigned int version) {
    ar & latencyStats.total_time_ms;
    ar & latencyStats.task_stats;
    ar & latencyStats.init_frame_time_ms;
}

template<class Archive>
void serialize(Archive & ar, PublishData::RSSInfo &info, const unsigned int version) {
    ar & info.is_rss_safe;
    ar & info.cur_dist_lon;
    ar & info.rss_safe_dist_lon;
    ar & info.acc_lon_range_minimum;
    ar & info.acc_lon_range_maximum;
    ar & info.acc_lat_left_range_minimum;
    ar & info.acc_lat_left_range_maximum;
    ar & info.acc_lat_right_range_minimum;
    ar & info.acc_lat_right_range_maximum;
}

template<class Archive>
void serialize(Archive & ar, PublishData::CriticalRegion &criticalRegion, const unsigned int version) {
    ar & criticalRegion.region;
}

template<class Archive>
void serialize(Archive & ar, PublishData::HybridAStartResult& a_star_result, const unsigned int version) {
    ar & a_star_result.x;
    ar & a_star_result.y;
    ar & a_star_result.phi;
    ar & a_star_result.v;
    ar & a_star_result.a;
    ar & a_star_result.steer;
    ar & a_star_result.accumulated_s;
    ar & a_star_result.gear;
    ar & a_star_result.update_result;
}

template<class Archive>
void serialize(Archive & ar, PublishData::PbTrajectory& pb_trajectory, const unsigned int version)
{
    ar & pb_trajectory.header;
    ar & pb_trajectory.map_origin_point;
    ar & pb_trajectory.trajectory_point;
    ar & pb_trajectory.estop;
    ar & pb_trajectory.adc_signals;
    ar & pb_trajectory.sweeper_signals;
    ar & pb_trajectory.path_point;
    ar & pb_trajectory.gear;
    ar & pb_trajectory.decision;
    ar & pb_trajectory.right_of_way_status;
    ar & pb_trajectory.has_right_of_way_status;
    ar & pb_trajectory.lane_id;
    ar & pb_trajectory.trajectory_type;
    ar & pb_trajectory.rss_info;
    ar & pb_trajectory.search_result;
    ar & pb_trajectory.iterator_smooth_result;
    ar & pb_trajectory.reference_line;
    ar & pb_trajectory.right_boundary;
    ar & pb_trajectory.left_boundary;
    ar & pb_trajectory.valet_parking_stage;
}



}
}

#endif //PLANNING_PUBLISH_H_
