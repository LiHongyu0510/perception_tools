#ifndef MAP_JUNCTION_H_
#define MAP_JUNCTION_H_

#include <vector>

#include "../CommonPublish.h"
#include "MapGeometry.h"

namespace PublishData {

struct Obstacle{
  Id id;
  Polygon polygon;
  Polygon slip_polygon;
};

struct LaneLink{
  Id from;
  Id to;
};

struct Connection{
  Id id;
  Id incomingRoad;
  Id connectingRoad;
  Id contactPoint;
  std::vector<LaneLink> lanelinks;
};

// A junction is the junction at-grade of two or more roads crossing.
struct Junction{
   Id id;
   bool is_rules = true;
   Polygon polygon;
   std::vector<Id> overlap_id;
   std::vector<Connection> connections;
   std::vector<Obstacle> obstacles; //expend unstructured map junction
};

}  // namespace PublishData


namespace boost {
namespace serialization {

template<class Archive>
void serialize(Archive & ar, PublishData::Obstacle &obs,
            const unsigned int version) {
    ar & obs.id;
    ar & obs.polygon;
    ar & obs.slip_polygon;
}

template<class Archive>
void serialize(Archive & ar, PublishData::LaneLink &link,
            const unsigned int version) {
    ar & link.from;
    ar & link.to;
}

template<class Archive>
void serialize(Archive & ar, PublishData::Connection &con,
            const unsigned int version) {
    ar & con.id;
    ar & con.incomingRoad;
    ar & con.connectingRoad;
    ar & con.contactPoint;
    ar & con.lanelinks;
}

template<class Archive>
void serialize(Archive & ar, PublishData::Junction &jun,
            const unsigned int version) {
    ar & jun.id;
    ar & jun.is_rules;
    ar & jun.polygon;
    ar & jun.overlap_id;
    ar & jun.connections;
    ar & jun.obstacles;
}

}
}

#endif // MAP_JUNCTION_H_