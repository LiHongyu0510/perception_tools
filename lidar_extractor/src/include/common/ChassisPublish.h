#ifndef CHASSIS_PUBLISH_H_
#define CHASSIS_PUBLISH_H_

#include "./CommonPublish.h"

namespace PublishData {

struct RubbishInfo{
  // The percentage of bin capacity occupied
  double rubbish_quantity = 0.0;
  //rubbish_box_remain value range 0.00 ~ 1.00
  double rubbish_box_remain = 0.0;
};

struct BatteryInfo{
  // Battery range in kilometers.
  int32_t battery_range_km = 0;
  //battery_power_remain value range 0.00 ~ 1.00;
  double battery_power_remain = 0.0;
};

struct WaterInfo{
  int32_t water_quantity = 0;
  //battery_power_remain value range 0.00 ~ 1.00;
  double water_box_remain = 0.0;
};
  
struct WheelSpeed {
  enum WheelSpeedType {
    FORWARD = 0,
    BACKWARD,
    STANDSTILL,
    INVALID
  };

 // rear right
  bool is_wheel_spd_rr_valid = false;
  WheelSpeedType wheel_direction_rr = WheelSpeedType::INVALID;
  double wheel_spd_rr = 0.0;
 // rear left
  bool is_wheel_spd_rl_valid = false;
  WheelSpeedType wheel_direction_rl = WheelSpeedType::INVALID;
  double wheel_spd_rl = 0.0;
 // front right
  bool is_wheel_spd_fr_valid = false;
  WheelSpeedType wheel_direction_fr = WheelSpeedType::INVALID;
  double wheel_spd_fr = 0.0;
 // front left
  bool is_wheel_spd_fl_valid = false;
  WheelSpeedType wheel_direction_fl = WheelSpeedType::INVALID;
  double wheel_spd_fl = 0.0;
};

struct Ultrasonic {
  bool valid = false;
  int32_t id = 0;
  double distance = 0.0; // m
  double range = 0.0;
  // installation position in vehicle coordinates, m
  Point3D translation;
  // installition angle in vehicle coordinates, rad
  Angle angle;
};

struct UltrasonicSense {
  uint64_t time_stamp;
  bool ultrasonic_enabled = true;
  std::vector<Ultrasonic> ultrasonic;
};

struct VehicleID {
  std::string vin;
  std::string plate;
  std::string other_unique_id;
};

enum GearPosition {
  GEAR_NEUTRAL = 0,
  GEAR_DRIVE,
  GEAR_REVERSE,
  GEAR_PARKING,
  GEAR_LOW,
  GEAR_INVALID,
  GEAR_NONE
};

struct Chassis {
  enum DrivingMode {
    COMPLETE_MANUAL = 0, // human drive
    COMPLETE_AUTO_DRIVE,
    AUTO_STEER_ONLY, // only steer
    AUTO_SPEED_ONLY, // include throttle and brake
    // security mode when manual intervention happens, only response status
    EMERGENCY_MODE
  };

  enum ErrorCode {
    NO_ERROR = 0,

    CMD_NOT_IN_PERIOD, // control cmd not in period

    // car chassis report error, like steer, brake, throttle, gear fault
    CHASSIS_ERROR,

    // classify the types of the car chassis errors
    CHASSIS_ERROR_ON_STEER,
    CHASSIS_ERROR_ON_BRAKE,
    CHASSIS_ERROR_ON_THROTTLE,
    CHASSIS_ERROR_ON_GEAR,

    MANUAL_INTERVENTION, // human manual intervention

    // receive car chassis can frame not in period
    CHASSIS_CAN_NOT_IN_PERIOD,

    UNKNOWN_ERROR
  };

  // 1.chassis also needs it own sending timestamp
  // uint64_t timestamp_ms = 0;

  // chassis also needs it own sending timestamp
  Header header;

  bool engine_started = false;//3;

  // Engine speed in RPM.
  double engine_rpm = 0.0;

  // Vehicle Speed in meters per second.
  double speed_mps = 0.0;

  // Vehicle odometer in meters.
  double odometer_m = 0.0;

  // Real throttle location in [%], ranging from 0 to 100.
  double throttle_percentage = 0.0;

  // Real brake location in [%], ranging from 0 to 100.
  double brake_percentage = 0.0;

  // Real steering location in [%], ranging from -100 to 100.
  // steering_angle / max_steering_angle
  // Clockwise: negative
  // CountClockwise: positive
  double steering_percentage = 0.0;

  // Applied steering torque in [Nm].
  double steering_torque_nm = 0.0;

  // Parking brake status.
  bool parking_brake = false;

  // 清扫车铰接角 -40°~40° 前后车厢中心线的夹角，右转为正
  double splice_angle = 0.0;
  bool wiper = false;
  // reserved, represents the error of eps、brake、gas、gear...
  // every module may have errors: watchdog、channel、calibration、connector...
  int32_t chassis_error_mask = 0;
  // Battery range in kilometers.
  BatteryInfo battery_info;
  RubbishInfo rubbish_info;
  DrivingMode driving_mode = DrivingMode::COMPLETE_MANUAL;
  ErrorCode error_code = ErrorCode::NO_ERROR;
  GearPosition gear_location = GearPosition::GEAR_NEUTRAL;
  VehicleSignal signal;
  EngageAdvice engage_advice;
  WheelSpeed wheel_speed;
  UltrasonicSense ultrasonic_sense;
  VehicleID vehicle_id;
};

} // namespace PublishData


namespace boost {
namespace serialization {

template<class Archive>
void serialize(Archive & ar, PublishData::RubbishInfo & rubbish_info,
                const unsigned int version) {
    ar & rubbish_info.rubbish_quantity;
    ar & rubbish_info.rubbish_box_remain;
}

template<class Archive>
void serialize(Archive & ar, PublishData::BatteryInfo & battery,
                const unsigned int version) {
    ar & battery.battery_range_km;
    ar & battery.battery_power_remain;
}

template<class Archive>
void serialize(Archive & ar, PublishData::WaterInfo & water_info,
                const unsigned int version) {
    ar & water_info.water_quantity;
    ar & water_info.water_box_remain;
}

template<class Archive>
void serialize(Archive & ar, PublishData::WheelSpeed & wheel_speed,
                const unsigned int version) {
    ar & wheel_speed.is_wheel_spd_rr_valid;
    ar & wheel_speed.wheel_direction_rr;
    ar & wheel_speed.wheel_spd_rr;
    ar & wheel_speed.is_wheel_spd_rl_valid;
    ar & wheel_speed.wheel_direction_rl;
    ar & wheel_speed.wheel_spd_rl;
    ar & wheel_speed.is_wheel_spd_fr_valid;
    ar & wheel_speed.wheel_direction_fr;
    ar & wheel_speed.wheel_spd_fr;
    ar & wheel_speed.is_wheel_spd_fl_valid;
    ar & wheel_speed.wheel_direction_fl;
    ar & wheel_speed.wheel_spd_fl;
}

template<class Archive>
void serialize(Archive & ar,
                PublishData::Ultrasonic & ultrasonic,
                const unsigned int version) {
    ar & ultrasonic.valid;
    ar & ultrasonic.id;
    ar & ultrasonic.distance;
    ar & ultrasonic.range;
    ar & ultrasonic.translation;
    ar & ultrasonic.angle;
}

template<class Archive>
void serialize(Archive & ar,
                PublishData::UltrasonicSense & ultrasonic_sense,
                const unsigned int version) {
    ar & ultrasonic_sense.time_stamp;
    ar & ultrasonic_sense.ultrasonic_enabled;
    ar & ultrasonic_sense.ultrasonic;
}

template<class Archive>
void serialize(Archive & ar,
                PublishData::VehicleID & vehicle_id,
                const unsigned int version) {
    ar & vehicle_id.vin;
    ar & vehicle_id.plate;
    ar & vehicle_id.other_unique_id;
}

template<class Archive>
void serialize(Archive & ar, PublishData::Chassis & chassis,
                const unsigned int version)
{
    ar & chassis.header;
    ar & chassis.engine_started;
    ar & chassis.engine_rpm;
    ar & chassis.speed_mps;
    ar & chassis.odometer_m;
    ar & chassis.throttle_percentage;
    ar & chassis.brake_percentage;
    ar & chassis.steering_percentage;
    ar & chassis.steering_torque_nm;
    ar & chassis.parking_brake;
    ar & chassis.splice_angle;
    ar & chassis.wiper;
    ar & chassis.chassis_error_mask;
    ar & chassis.battery_info;
    ar & chassis.rubbish_info;
    ar & chassis.driving_mode;
    ar & chassis.error_code;
    ar & chassis.gear_location;
    ar & chassis.signal;
    ar & chassis.engage_advice;
    ar & chassis.wheel_speed;
    ar & chassis.ultrasonic_sense;
    ar & chassis.vehicle_id;
}

}
}

#endif // CHASSIS_PUBLISH_H_
