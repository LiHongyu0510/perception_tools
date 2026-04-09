#ifndef MAP_OPEN_SPACE_H_
#define MAP_OPEN_SPACE_H_

#include <vector>
#include "../CommonPublish.h"
#include "MapGeometry.h"
#include "MapJunction.h"
#include "MapParkingSpace.h"


namespace PublishData {

struct OpenSpaceConnection{
  Id id;
  Id incomingRoad;
  Id outcomingRoad;
  Id contactStartPoint;
  Id contactEndPoint;
  std::vector<LaneLink> lanelinks;
};
		
struct OpenSpace{
   Id id;
   bool is_rules = false;
   Polygon polygon;
   Polygon slip_polygon;
   std::vector<Id> overlap_id;
   std::vector<OpenSpaceConnection> connections;
   std::vector<Obstacle> obstacles;
   std::vector<ParkingSpace> parkingspaces;
};
		
}


namespace boost {
namespace serialization {

template<class Archive>
void serialize(Archive & ar, PublishData::OpenSpaceConnection &conn,
            const unsigned int version) {
    ar & conn.id;
    ar & conn.incomingRoad;
    ar & conn.outcomingRoad;
    ar & conn.contactStartPoint;
    ar & conn.contactEndPoint;
    ar & conn.lanelinks;
}

template<class Archive>
void serialize(Archive & ar, PublishData::OpenSpace &openSpace,
            const unsigned int version) {
    ar & openSpace.id;
    ar & openSpace.is_rules;
    ar & openSpace.polygon;
    ar & openSpace.slip_polygon;
    ar & openSpace.overlap_id;
    ar & openSpace.connections;
    ar & openSpace.obstacles;
    ar & openSpace.parkingspaces;
}

}
}


#endif // MAP_OPEN_SPACE_H_
