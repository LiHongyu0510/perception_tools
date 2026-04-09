#ifndef MAP_ROAD_H_
#define MAP_ROAD_H_

#include <vector>

#include "../CommonPublish.h"
#include "MapGeometry.h"

namespace PublishData {

struct BoundaryEdge {
  Curve curve;

  enum BoundaryEdgeType {
    UNKNOWN  = 0,
    NORMAL,
    LEFT_BOUNDARY,
    RIGHT_BOUNDARY,
  };

  BoundaryEdgeType type = BoundaryEdgeType::UNKNOWN;
};

struct BoundaryPolygon {
  std::vector<BoundaryEdge> edge;
};

// boundary with holes
struct RoadBoundary {
  BoundaryPolygon outer_polygon;
  // if boundary without hole, hole is null
  std::vector<BoundaryPolygon> hole;
};

struct RoadROIBoundary {
  Id id;
  std::vector<RoadBoundary> road_boundaries;
};

// road section defines a road cross-section, At least one section must be
// defined in order to
// use a road, If multiple road sections are defined, they must be listed in
// order along the road
struct RoadSection {
  Id id;
  // lanes contained in this section
  std::vector<Id> lane_id;
  // boundary of section
  RoadBoundary boundary;
};

// The road is a collection of traffic elements, such as lanes, road boundary
// etc.
// It provides general information about the road.
struct Road {
  Id id;
  std::vector<RoadSection> section;

  // if lane road not in the junction, junction id is null.
  Id junction_id;
  Id open_space_id;
  Id pncjunction_id;
  Id safetyisland_id;

  enum RoadType {
    UNKNOWN  = 0,
    HIGHWAY,
    CITY_ROAD,
    PARK 
  };
  RoadType type  = RoadType::UNKNOWN;
};

}  // namespace relative_map

namespace boost {
namespace serialization {

template<class Archive>
void serialize(Archive & ar, PublishData::BoundaryEdge &edge,
            const unsigned int version) {
    ar & edge.curve;
    ar & edge.type;
}

template<class Archive>
void serialize(Archive & ar, PublishData::BoundaryPolygon &polygon,
            const unsigned int version) {
    ar & polygon.edge;
}

template<class Archive>
void serialize(Archive & ar, PublishData::RoadBoundary &boundary,
            const unsigned int version) {
    ar & boundary.outer_polygon;
    ar & boundary.hole;
}

template<class Archive>
void serialize(Archive & ar, PublishData::RoadROIBoundary &roiBoundary,
            const unsigned int version) {
    ar & roiBoundary.id;
    ar & roiBoundary.road_boundaries;
}

template<class Archive>
void serialize(Archive & ar, PublishData::RoadSection &section,
            const unsigned int version) {
    ar & section.id;
    ar & section.lane_id;
    ar & section.boundary;
}

template<class Archive>
void serialize(Archive & ar, PublishData::Road &road,
            const unsigned int version) {
    ar & road.id;
    ar & road.section;
    ar & road.junction_id;
    ar & road.open_space_id;
    ar & road.type;
}

}
}

#endif // MAP_ROAD_H_

