#ifndef COMMON_PUBLISH_H_
#define COMMON_PUBLISH_H_

#include <boost/archive/basic_binary_iprimitive.hpp>
#include <boost/archive/binary_iarchive.hpp>
#include <boost/archive/binary_oarchive.hpp>
#include <boost/archive/text_iarchive.hpp>
#include <boost/archive/text_oarchive.hpp>
#include <boost/serialization/list.hpp>
#include <boost/serialization/vector.hpp>
#include <cmath>
#include <fstream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace PublishData {
enum CarType { Type_NULL = 0, Type_PA, Type_PB, Type_PC, Type_PD };

enum CarType_e {
  CarType_NULL = 0,
  CarType_PA = 1,
  CarType_PB = 2,
  CarType_PC = 3,
  CarType_PD = 4,
  CarType_PE = 5,
};

enum VCU_TYPE { VCU_TYPE_NULL = 0, VCU_TYPE_A, VCU_TYPE_B };

enum DeviceAction {
  MOVE_NONE = 0,    // 保持状态
  MOVE_UP,          // 提升
  MOVE_DOWN,        // 下降
  BUCKET_ROLL_OUT,  // 倒斗翻转
  BUCKET_ROLL_BACK  // 倒斗回正
};

enum ObstacleType {
  ST_UNKNOWN = 0,
  ST_UNKNOWN_MOVABLE,    // 1.未知移动物体
  ST_UNKNOWN_UNMOVABLE,  // 2.未知不可移动物体
  ST_CAR,                // 3.小汽车
  ST_VAN,                // 4.厢式货车
  ST_TRUCK,              // 5.卡车
  ST_BUS,                // 6.巴士
  ST_CYCLIST,            // 7.自行车
  ST_MOTORCYCLIST,       // 8.摩托车
  ST_TRICYCLIST,         // 9.三轮车
  ST_PEDESTRIAN,         // 10.行人
  ST_TRAFFICCONE,        // 11.交通锥
  ST_SPEED_BUMP,         // 12.减速带
  ST_UNCOVERED_SEWER,    // 13.未填充的下水道
  ST_UNCOVERED_PIPE,     // 14.裸漏在路面的水管
  ST_UNCOVERED_CABLE,    // 15..裸漏在路面的电缆
  ST_BULGE_OBJECT,       // 16.凸出路面的砖块、石头、井盖等车辆要绕行的物体
  ST_FLEXIBLE_PLANT,     // 17.花草树叶等可变形的植物
  ST_UNFLEXIBLE_PLANT    // 18.树枝、树干等不可变形植物
};

enum GearPosition {
  GEAR_INVALID = 0,
  GEAR_PARKING,
  GEAR_REVERSE,
  GEAR_NEUTRAL,
  GEAR_DRIVE
};

struct Id {
  std::string id;
};

// A unit quaternion that represents a spatial rotation. See the link below for
// details.
//   https://en.wikipedia.org/wiki/Quaternions_and_spatial_rotation
// The scalar part qw can be omitted. In this case, qw should be calculated by
//   qw = sqrt(1 - qx * qx - qy * qy - qz * qz).
struct Quaternion {
  double qx = 0.0;
  double qy = 0.0;
  double qz = 0.0;
  double qw = 0.0;
};

struct Angle {
  double roll = 0.0;
  double pitch = 0.0;
  double yaw = 0.0;
};

// A point in the map reference frame. The map defines an origin, whose
// coordinate is (0, 0, 0).
// Most modules, including localization, perception, and prediction, generate
// results based on the map reference frame.
// Currently, the map uses Universal Transverse Mercator (UTM) projection. See
// the link below for the definition of map origin.
//   https://en.wikipedia.org/wiki/Universal_Transverse_Mercator_coordinate_system
// The z field of PointENU can be omitted. If so, it is a 2D location and we do
// not care its height.
struct PointENU {
  double x = 0.0;  // East from the origin, in meters.
  double y = 0.0;  // North from the origin, in meters.
  double z = 0.0;  // Up from the WGS-84 ellipsoid, in meters.
};

// A point in the global reference frame. Similar to PointENU, PointLLH allows
// omitting the height field for representing a 2D location.
struct PointLLH {
  // Longitude in degrees, ranging from -180 to 180.
  double lon = 0.0;
  // Latitude in degrees, ranging from -90 to 90.
  double lat = 0.0;
  // WGS-84 ellipsoid height in meters.
  double height = 0.0;
};

struct Point {
  double x = 0.0;
  double y = 0.0;
  double z = 0.0;
};

// A general 2D point. Its meaning and units depend on context, and must be
// explained in comments.
struct Point2D {
  double x = 0.0;
  double y = 0.0;
};

// A general 3D point. Its meaning and units depend on context, and must be
// explained in comments.
struct Point3D {
  Point3D() = default;
  Point3D(const double& x, const double& y) : x(x), y(y) {}
  Point3D(const double& x, const double& y, const double& z)
      : x(x), y(y), z(z) {}
  double x = 0.0;
  double y = 0.0;
  double z = 0.0;
  int avoidance;  // meters.
  int is_segment_end;
  int edgewise;
  int u_turn;
};

struct Velocity {
  double x;  // m/s  根据速率和运动方向计算，相对值
  double y;  // m/s   根据速率和运动方向算，相对值
  double z;  // m/s  没有
};

struct SLPoint {
  double s = 0.0;
  double l = 0.0;
};

struct FrenetFramePoint {
  double s = 0.0;
  double l = 0.0;
  double dl = 0.0;
  double ddl = 0.0;
};

struct SpeedPoint {
  double s = 0.0;
  double t = 0.0;
  // speed (m/s)
  double v = 0.0;
  // acceleration (m/s^2)
  double a = 0.0;
  // jerk (m/s^3)
  double da = 0.0;
};

// Roll/pitch/yaw that represents a rotation with intrinsic sequence z-x-y.
// in world coordinate (East/North/Up)
// The roll, in (-pi/2, pi/2), corresponds to a rotation around the y-axis.
// The pitch, in [-pi, pi), corresponds to a rotation around the x-axis.
// The yaw, in [-pi, pi), corresponds to a rotation around the z-axis.
// The direction of rotation follows the right-hand rule.
struct EulerAngles {
  double pitch;
  double roll;
  double yaw;
};

struct PathPoint {
  // coordinates
  Point3D position_xyz;  // map coordinate

  // direction on the x-y plane
  double theta = 0.0;
  // accumulated distance from beginning of the path
  double s = 0.0;
  // distance to the road center line, be 0.0 when in open space
  double l = 0.0;

  // curvature on the x-y planning
  double kappa = 0.0;
  // derivative of kappa w.r.t s.
  double dkappa = 0.0;
  // derivative of derivative of kappa w.r.t s.
  double ddkappa = 0.0;

  // The lane ID where the path point is on
  Id lane_id;

  // derivative of x and y w.r.t parametric parameter t in CosThetareferenceline
  double x_derivative = 0.0;
  double y_derivative = 0.0;
  GearPosition gear;
};

struct Path {
  std::string name;
  std::vector<PathPoint> path_point;
};

struct GaussianInfo {
  // Information of gaussian distribution
  double sigma_x = 0.0;
  double sigma_y = 0.0;
  double correlation = 0.0;
  // Information of representative uncertainty area
  double area_probability = 0.0;
  double ellipse_a = 0.0;
  double ellipse_b = 0.0;
  double theta_a = 0.0;
};

struct TrajectoryPoint {
  // path point
  PathPoint path_point;
  // linear velocity
  double v = 0.0;  // in [m/s]
  // linear acceleration
  double a = 0.0;
  // relative time from beginning of the trajectory, unit seconds
  double relative_time = 0.0;
  // longitudinal jerk
  double da = 0.0;
  // The angle between vehicle front wheel and vehicle longitudinal axis
  double steer = 0.0;

  // Gaussian probability information
  GaussianInfo gaussian_info;
};

struct Trajectory {
  std::string name;
  double probability = 0.0;  // probability of this trajectory
  std::vector<TrajectoryPoint> trajectory_points;
};

struct VehicleMotionPoint {
  // trajectory point
  TrajectoryPoint trajectory_point;  // 1;
  // The angle between vehicle front wheel and vehicle longitudinal axis
  double steer = 0.0;
};

struct VehicleMotion {
  std::string name;
  std::vector<VehicleMotionPoint> vehicle_motion_point;
};

struct VehicleSignal {
  enum TurnSignal { TURN_NONE = 0, TURN_LEFT = 1, TURN_RIGHT = 2 };
  TurnSignal turn_signal = TurnSignal::TURN_NONE;

  // lights enable command
  bool high_beam = false;
  bool low_beam = false;
  bool horn = false;
  bool fog_light = false;
  bool emergency_light = false;
};

// This is the engage advice that published by critical runtime modules.
struct EngageAdvice {
  enum Advice {
    UNKNOWN = 0,
    DISALLOW_ENGAGE = 1,
    READY_TO_ENGAGE = 2,
    KEEP_ENGAGED = 3,
    PREPARE_DISENGAGE = 4
  };

  Advice advice = DISALLOW_ENGAGE;
  std::string reason;
};

struct Status {
  int word;
  std::string msg = "normal";
};

struct PbHeader {
  // struct publishing time in ms. It is recommended to obtain
  // timestamp_ms from Time::now(), right before calling and publish().
  uint64_t start_timestamp = 0;
  // planning tiemstamp  unit ms
  uint64_t plan_timestamp = 0;
  // peridiction Sensor timestamp for millisecond.
  uint64_t prediction_timestamp = 0;
  // Camera Sensor timestamp for millisecond.
  uint64_t camera_timestamp = 0;
  // chassis Sensor timestamp for millisecond.
  uint64_t chassis_timestamp = 0;
  // location Sensor timestamp for millisecond.
  uint64_t location_timestamp = 0;
  // computer end tiemstamp unit ms
  uint64_t end_timestamp = 0;
  // run cost time unit ms
  uint64_t total_time = 0;
  // run sequence start from 0, module alg run once ++1
  uint64_t sequence_num = 0;
  // status
  Status status;
};

// Error codes enum for API's categorized by modules.
enum ErrorCode {
  // No error, returns on success.
  OK = 0,

  // 不影响车辆行驶的错误
  FIRST_LEVEL_ERROR,

  // 影响车辆性能，需限制行驶的错误，比如限速限区域
  SECOND_LEVEL_ERROR,

  // 自动驾驶最高等级的严重错误，此时应立即安全停车或请求人工接管
  THIRD_LEVEL_ERROR,

  // 不属于已知错误，自动驾驶系统不能确定错误等级，人工确定后归类到前三种错误
  UNKNOWN_LEVEL_ERROR = 100
};

// 决策规划的规划状态
enum LocalPlanningTaskStatus {
  TASK_UNKNOWN = 0,  // 未定义
  WAITING_TASK,      // 等待任务中   (决策规划等待任务输入状态）
  PROCESS,           // 执行中      (决策规划可输出有效轨迹状态)
  AVOIDING,          // 避让中     （决策规划在避让、脱困、靠边过程中状态）
  BLOCKING,          // 堵塞中      (决策规划堵塞无法行驶）
  FINISH,  // 完成       （决策规划到达任务规划给予的任务路径最终点状态）
  MANUAL_INTERRUPT,  // 人工接管中断（决策规划在人工接管时状态）
  FAILED             // 失败       （决策规划异常失败状态）
};

struct StatusPb {
  ErrorCode error_code = ErrorCode::OK;
  std::string msg;
};
// 决策规划的泊车状态
enum ValetParkingStage {
  PARKING_STAGE_NONE = 0,  // 没有泊车信号
  PARKING_SELECT_SPACE,    // 选择泊车位
  PARKING_IN,              // 泊车入库中
  // PARKING_IN_FINISH,       //泊车入库完成 用PARKING_TASK_FINISH替代
  //   PARKING_TASK_EXECUTING,  // 泊车任务执行中 没有使用上故注释掉
  PARKING_OUT,         // 出库中
  PARKING_OUT_FINISH,  // 出库完成
  // 倒垃圾阶段
  PARKING_DUMPING_PRE_CHECK_STAGE,
  PARKING_DOCKING_DUSTBIN_ADJUST_STAGE,
  PARKING_STATIC_LIFT_DUSTBIN_STAGE,
  PARKING_DOCKING_DUSTBIN_STAGE,
  PARKING_STATIC_DUMPING_CLEAN_DUSTBIN_STAGE,
  PARKING_DUMPING_FINISH_AND_OUT_STAGE,
  PARKING_DUSTBIN_RESET_STAGE,
  // 充电对接
  PARKING_CHARGING,
  // 加水对接
  WATERFILLING_UNCOVER,  // 打开加水盖
  // 补给对接
  SUPPLYING,
  // 任务异常状态
  PARKING_ERROR,
  CHARGING_ERROR,
  RECYCLING_ERROR,
  WATERFILLING_ERROR,
  SUPPLYING_TASK_ERROR,
  // 任务完成标志
  PARKING_TASK_FINISH,  // 泊车任务完成
  CHARGING_TASK_FINISH,
  RECYCLING_TASK_FINISH,
  WATERFILLING_TASK_FINISH,
  SUPPLYING_TASK_FINISH
};

struct Header {
  // Module name.
  std::string module_name;
  // data version
  std::string version;
  // Message publishing time, unit ms
  uint64_t timestamp = 0;
  std::string time_stamp_str;  // routing 自用
  // Sequence number for each message. Each module maintains its own counter for
  // sequence_num, always starting from 1 on boot.
  uint32_t sequence_num = 0;
  // module runonce cost time,uint ms
  uint32_t cost_time = 0;

  uint64_t lidar_timestamp = 0;
  uint64_t camera_timestamp = 0;
  uint64_t radar_timestamp = 0;

  StatusPb status;
};

struct Pose {
  // Position of the vehicle reference point (VRP) in the map reference frame.
  // The VRP is the center of rear axle.
  Point3D position_xyz;
  // Position of the vehicle reference point (VRP) in the map lon lat heigh
  // frame.
  PointLLH position_llh;

  // A quaternion that represents the rotation from the IMU coordinate
  // (Right/Forward/Up) to the
  // world coordinate (East/North/Up).
  Quaternion orientation;

  // Linear velocity of the VRP in the map reference frame.
  // East/north/up in meters per second.
  Point3D linear_velocity;

  // Linear acceleration of the VRP in the map reference frame.
  // East/north/up in meters per square second.
  Point3D linear_acceleration;

  // Angular velocity of the vehicle in the map reference frame.
  // Around east/north/up axes in radians per second.
  Point3D angular_velocity;

  // Heading
  // The heading is zero when the car is facing East and positive when facing
  // North.
  double heading = 0.0;

  // Linear acceleration of the VRP in the vehicle reference frame.
  // Right/forward/up in meters per square second.
  Point3D linear_acceleration_vrf;

  // Angular velocity of the VRP in the vehicle reference frame.
  // Around right/forward/up axes in radians per second.
  Point3D angular_velocity_vrf;

  // Roll/pitch/yaw that represents a rotation with intrinsic sequence z-x-y.
  // in world coordinate (East/North/Up)
  // The roll, in (-pi/2, pi/2), corresponds to a rotation around the y-axis.
  // The pitch, in [-pi, pi), corresponds to a rotation around the x-axis.
  // The yaw, in [-pi, pi), corresponds to a rotation around the z-axis.
  // The direction of rotation follows the right-hand rule.
  Point3D euler_angles;
};

// This is the engage advice that published by critical runtime modules.
struct DriveEvent {
  enum Type { CRITICAL = 0, PROBLEM = 1, DESIRED = 2, OUT_OF_SCOPE = 3 };

  Header header;
  std::string event;
  Pose location;
  std::vector<Type> types;
  bool is_reportable = false;
};

enum SiteType {
  ST_NONE = 0,
  ST_CHARGING = 1,
  ST_RECYCLING = 2,
  ST_PARKING = 3
};

struct S_OBJECTHEAD {
  unsigned long long ullTimestamp;
  long emSensorType;
  long iTargetCounter;
};

}  // namespace PublishData

namespace boost {
namespace serialization {

template <class Archive>
void serialize(Archive& ar, PublishData::Id& id, const unsigned int version) {
  ar & id.id;
}

template <class Archive>
void serialize(Archive& ar, PublishData::Quaternion& quaternion,
               const unsigned int version) {
  ar & quaternion.qx;
  ar & quaternion.qy;
  ar & quaternion.qz;
  ar & quaternion.qw;
}

template <class Archive>
void serialize(Archive& ar, PublishData::Angle& angle,
               const unsigned int version) {
  ar & angle.roll;
  ar & angle.pitch;
  ar & angle.yaw;
}

template <class Archive>
void serialize(Archive& ar, PublishData::PointENU& point_enu,
               const unsigned int version) {
  ar & point_enu.x;
  ar & point_enu.y;
  ar & point_enu.z;
}

template <class Archive>
void serialize(Archive& ar, PublishData::PointLLH& point_llh,
               const unsigned int version) {
  ar & point_llh.lon;
  ar & point_llh.lat;
  ar & point_llh.height;
}

template <class Archive>
void serialize(Archive& ar, PublishData::Point& point,
               const unsigned int version) {
  ar & point.x;
  ar & point.y;
  ar & point.z;
}

template <class Archive>
void serialize(Archive& ar, PublishData::Point2D& point_2d,
               const unsigned int version) {
  ar & point_2d.x;
  ar & point_2d.y;
}

template <class Archive>
void serialize(Archive& ar, PublishData::Point3D& point_3d,
               const unsigned int version) {
  ar & point_3d.x;
  ar & point_3d.y;
  ar & point_3d.z;
}

template <class Archive>
void serialize(Archive& ar, PublishData::Velocity& velocity,
               const unsigned int version) {
  ar & velocity.x;
  ar & velocity.y;
  ar & velocity.z;
}

template <class Archive>
void serialize(Archive& ar, PublishData::SLPoint& slpoint,
               const unsigned int version) {
  ar & slpoint.s;
  ar & slpoint.l;
}

template <class Archive>
void serialize(Archive& ar, PublishData::FrenetFramePoint& ffpoint,
               const unsigned int version) {
  ar & ffpoint.s;
  ar & ffpoint.l;
  ar & ffpoint.dl;
  ar & ffpoint.ddl;
}

template <class Archive>
void serialize(Archive& ar, PublishData::SpeedPoint& spoint,
               const unsigned int version) {
  ar & spoint.s;
  ar & spoint.t;
  ar & spoint.v;
  ar & spoint.a;
  ar & spoint.da;
}

template <class Archive>
void serialize(Archive& ar, PublishData::EulerAngles& eulerAngles,
               const unsigned int version) {
  ar & eulerAngles.pitch;
  ar & eulerAngles.roll;
  ar & eulerAngles.yaw;
}

template <class Archive>
void serialize(Archive& ar, PublishData::PathPoint& path_point,
               const unsigned int version) {
  ar & path_point.position_xyz;
  ar & path_point.theta;
  ar & path_point.s;
  ar & path_point.l;
  ar & path_point.kappa;
  ar & path_point.dkappa;
  ar & path_point.ddkappa;
  ar & path_point.lane_id;
  ar & path_point.x_derivative;
  ar & path_point.y_derivative;
  ar & path_point.gear;
}

template <class Archive>
void serialize(Archive& ar, PublishData::Path& path,
               const unsigned int version) {
  ar & path.name;
  ar & path.path_point;
}

template <class Archive>
void serialize(Archive& ar, PublishData::GaussianInfo& info,
               const unsigned int version) {
  ar & info.sigma_x;
  ar & info.sigma_y;
  ar & info.correlation;
  ar & info.area_probability;
  ar & info.ellipse_a;
  ar & info.ellipse_b;
  ar & info.theta_a;
}

template <class Archive>
void serialize(Archive& ar, PublishData::TrajectoryPoint& trajectory_point,
               const unsigned int version) {
  ar & trajectory_point.path_point;
  ar & trajectory_point.v;
  ar & trajectory_point.a;
  ar & trajectory_point.relative_time;
  ar & trajectory_point.da;
  ar & trajectory_point.steer;
  ar & trajectory_point.gaussian_info;
}

template <class Archive>
void serialize(Archive& ar, PublishData::Trajectory& trajectory,
               const unsigned int version) {
  ar & trajectory.name;
  ar & trajectory.probability;
  ar & trajectory.trajectory_points;
}

template <class Archive>
void serialize(Archive& ar, PublishData::VehicleMotionPoint& vmpoint,
               const unsigned int version) {
  ar & vmpoint.trajectory_point;
  ar & vmpoint.steer;
}

template <class Archive>
void serialize(Archive& ar, PublishData::VehicleMotion& vm,
               const unsigned int version) {
  ar & vm.name;
  ar & vm.vehicle_motion_point;
}

template <class Archive>
void serialize(Archive& ar, PublishData::VehicleSignal& vehicle_single,
               const unsigned int version) {
  ar & vehicle_single.turn_signal;
  ar & vehicle_single.high_beam;
  ar & vehicle_single.low_beam;
  ar & vehicle_single.horn;
  ar & vehicle_single.fog_light;
  ar & vehicle_single.emergency_light;
}

template <class Archive>
void serialize(Archive& ar, PublishData::EngageAdvice& engageAdvice,
               const unsigned int version) {
  ar & engageAdvice.advice;
  ar & engageAdvice.reason;
}

template <class Archive>
void serialize(Archive& ar, PublishData::Status& status,
               const unsigned int version) {
  ar & status.word;
  ar & status.msg;
}

template <class Archive>
void serialize(Archive& ar, PublishData::PbHeader& pbHeader,
               const unsigned int version) {
  ar & pbHeader.start_timestamp;
  ar & pbHeader.plan_timestamp;
  ar & pbHeader.prediction_timestamp;
  ar & pbHeader.camera_timestamp;
  ar & pbHeader.chassis_timestamp;
  ar & pbHeader.location_timestamp;
  ar & pbHeader.end_timestamp;
  ar & pbHeader.total_time;
  ar & pbHeader.sequence_num;
  ar & pbHeader.status;
}

template <class Archive>
void serialize(Archive& ar, PublishData::StatusPb& status,
               const unsigned int version) {
  ar & status.error_code;
  ar & status.msg;
}

template <class Archive>
void serialize(Archive& ar, PublishData::Header& header,
               const unsigned int version) {
  ar & header.module_name;
  ar & header.version;
  ar & header.timestamp;
  ar & header.sequence_num;
  ar & header.cost_time;
  ar & header.lidar_timestamp;
  ar & header.camera_timestamp;
  ar & header.radar_timestamp;
  ar & header.status;
}

template <class Archive>
void serialize(Archive& ar, PublishData::Pose& pose,
               const unsigned int version) {
  ar & pose.position_xyz;
  ar & pose.position_llh;
  ar & pose.orientation;
  ar & pose.linear_velocity;
  ar & pose.linear_acceleration;
  ar & pose.angular_velocity;
  ar & pose.heading;
  ar & pose.linear_acceleration_vrf;
  ar & pose.angular_velocity_vrf;
  ar & pose.euler_angles;
}

template <class Archive>
void serialize(Archive& ar, PublishData::DriveEvent& event,
               const unsigned int version) {
  ar & event.header;
  ar & event.event;
  ar & event.location;
  ar & event.types;
  ar & event.is_reportable;
}

template <class Archive>
void serialize(Archive& ar, PublishData::S_OBJECTHEAD& objectHead,
               const unsigned int version) {
  ar & objectHead.ullTimestamp;
  ar & objectHead.emSensorType;
  ar & objectHead.iTargetCounter;
}

}  // namespace serialization
}  // namespace boost

#endif  // COMMON_PUBLISH_H_
