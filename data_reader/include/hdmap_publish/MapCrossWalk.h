#ifndef MAP_CROSSWALK_H_
#define MAP_CROSSWALK_H_

#include <vector>

#include "../CommonPublish.h"
#include "MapGeometry.h"
#include "MapJunction.h"

namespace PublishData {
struct CrosswalkLink {
  Id from;
  Id to;
  Point from_point;
  Point to_point;
};

struct CrosswalkConnection {
  Id id;
  Id incomingRoad;
  Id outcomingRoad;
  Id contactStartPoint;
  Id contactEndPoint;
  std::vector<CrosswalkLink> lanelinks;
};
// Crosswalk is a place designated for pedestrians to cross a road.
struct Crosswalk {
  Id id;
  bool is_rules = true;
  Polygon polygon;
  std::vector<Id> overlap_id;
  std::vector<CrosswalkConnection> connections;
  // std::vector<Signal> traffic_lights;
  std::vector<Obstacle> obstacles;
};
}  // namespace PublishData

namespace boost {
namespace serialization {

template <class Archive>
void serialize(Archive &ar, PublishData::Crosswalk &crossWalk,
               const unsigned int version) {
  ar & crossWalk.id;
  ar & crossWalk.is_rules;
  ar & crossWalk.polygon;
  ar & crossWalk.overlap_id;
  ar & crossWalk.connections;
  ar & crossWalk.obstacles;
}

template <class Archive>
void serialize(Archive &ar, PublishData::CrosswalkConnection &crosswalkConnection,
               const unsigned int version) {
  ar & crosswalkConnection.id;
  ar & crosswalkConnection.incomingRoad;
  ar & crosswalkConnection.outcomingRoad;
  ar & crosswalkConnection.contactStartPoint;
  ar & crosswalkConnection.contactEndPoint;
  ar & crosswalkConnection.lanelinks;
}

template <class Archive>
void serialize(Archive &ar, PublishData::CrosswalkLink &crosswalkLink,
               const unsigned int version) {
  ar & crosswalkLink.from;
  ar & crosswalkLink.to;
  ar & crosswalkLink.from_point;
  ar & crosswalkLink.to_point;
}


}  // namespace serialization
}  // namespace boost

#endif  // MAP_CROSSWALK_H_
