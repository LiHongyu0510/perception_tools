#ifndef MAP_PARKING_SPACE_H_
#define MAP_PARKING_SPACE_H_

#include <vector>

#include "../CommonPublish.h"
#include "MapGeometry.h"
#include "MapJunction.h"

namespace PublishData
{

  // ParkingSpace is a place designated to park a car.
  struct ParkingSpace
  {
    Id id;
    bool is_rules = false;
    Polygon polygon;
    std::vector<Id> overlap_id;
    double heading = 0.0;
    enum SpaceType
    {
      NORMAL = 0,
      GARBAGE_STATION = 1,
      CHARGE_STATION = 2,
      WATER_STATION=3,
    };
    SpaceType type = SpaceType::NORMAL;
  };

  // ParkingLot is a place for parking cars.
  struct ParkingLot
  {
    Id id;
    Polygon polygon;
    std::vector<Id> overlap_id;
    std::vector<Connection> connections;
    std::vector<Obstacle> obstacles;
    std::vector<ParkingSpace> parkingspaces;
  };

} // namespace PublishData

namespace boost
{
  namespace serialization
  {

    template <class Archive>
    void serialize(Archive &ar, PublishData::ParkingSpace &parkingSpace,
                   const unsigned int version)
    {
      ar &parkingSpace.id;
      ar &parkingSpace.is_rules;
      ar &parkingSpace.polygon;
      ar &parkingSpace.overlap_id;
      ar &parkingSpace.heading;
      ar &parkingSpace.type;
    }

    template <class Archive>
    void serialize(Archive &ar, PublishData::ParkingLot &parkingLot,
                   const unsigned int version)
    {
      ar &parkingLot.id;
      ar &parkingLot.polygon;
      ar &parkingLot.overlap_id;
      ar &parkingLot.connections;
      ar &parkingLot.obstacles;
      ar &parkingLot.parkingspaces;
    }

  }
}

#endif // MAP_PARKING_SPACE_H_
