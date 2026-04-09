#ifndef MAP_PARKING_SPACE_H_
#define MAP_PARKING_SPACE_H_

#include <vector>

#include "../CommonPublish.h"
#include "MapGeometry.h"
#include "MapJunction.h"

namespace PublishData {

// ParkingSpace is a place designated to park a car.
struct ParkingSpace {
  Id id;
  bool is_visible = false;
  Polygon polygon;
  std::vector<Id> overlap_id;
  double heading = 0.0;
  enum SpaceType {
    PARKING = 1,                 // 普通停车位
    CHARGING = 2,                // 自动充电站
    CHARGING_MANUAL = 3,         // 手动充电站
    RECYCLING = 4,               // 对桶倒垃圾
    RECYCLING_ON_SPOT = 5,       // 就地倒垃圾
    WATERFILLING = 6,            // 自动注水站
    WATERFILLING_MANUAL = 7,     // 手动注水站
    SUPPLYING = 8,               // 自动补给站
    SUPPLYING_MANUAL = 9,        // 手动补给站
    PICKUP_STATION = 10,         // 临时停靠站
    OBSERVE_STATION = 11,        // 观察区
    RECYCLING_INTELLIGENT = 12,  // 智能垃圾处理站
  };
  SpaceType type = SpaceType::PARKING;
  bool is_parking_space_support_take_shelter = false;  // 避雨
};

// ParkingLot is a place for parking cars.
struct ParkingLot {
  Id id;
  Polygon polygon;
  std::vector<Id> overlap_id;
  std::vector<Connection> connections;
  std::vector<Obstacle> obstacles;
  std::vector<ParkingSpace> parkingspaces;
};

}  // namespace PublishData

namespace boost {
namespace serialization {

template <class Archive>
void serialize(Archive &ar, PublishData::ParkingSpace &parkingSpace,
               const unsigned int version) {
  ar & parkingSpace.id;
  ar & parkingSpace.is_visible;
  ar & parkingSpace.polygon;
  ar & parkingSpace.overlap_id;
  ar & parkingSpace.heading;
  ar & parkingSpace.type;
  ar & parkingSpace.is_parking_space_support_take_shelter;
}

template <class Archive>
void serialize(Archive &ar, PublishData::ParkingLot &parkingLot,
               const unsigned int version) {
  ar & parkingLot.id;
  ar & parkingLot.polygon;
  ar & parkingLot.overlap_id;
  ar & parkingLot.connections;
  ar & parkingLot.obstacles;
  ar & parkingLot.parkingspaces;
}

}  // namespace serialization
}  // namespace boost

#endif  // MAP_PARKING_SPACE_H_
