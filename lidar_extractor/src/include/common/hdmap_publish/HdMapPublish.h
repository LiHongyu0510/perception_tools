#ifndef HDMAP_PUBLISH_H_
#define HDMAP_PUBLISH_H_

#include <string>
#include <vector>

#include "../CommonPublish.h"
#include "MapClearArea.h"
#include "MapCrossWalk.h"
#include "MapJunction.h"
#include "MapLane.h"
#include "MapOverlap.h"
#include "MapSignal.h"
#include "MapSpeedBump.h"
#include "MapStopSign.h"
#include "MapYieldSign.h"
#include "MapRoad.h"
#include "MapParkingSpace.h"
#include "MapPncJunction.h"
#include "MapRsu.h"
#include "MapOpenSpace.h"

namespace PublishData {

// This message defines how we project the ellipsoidal Earth surface to a plane.
struct Projection {
  // PROJ.4 setting:
  // "+proj;//tmerc +lat_0;//{origin.lat} +lon_0;//{origin.lon} +k;//{scale_factor}
  // +ellps;//WGS84 +no_defs"
  std::string proj;
};

struct HdmapHeader {
  std::string version;
  std::string date;
  std::string district;
  std::string generation;
  std::string rev_major;
  std::string rev_minor;
  std::string vendor;
  Projection projection;
  double left = 0.0;
  double top = 0.0;
  double right = 0.0;
  double bottom = 0.0;
};

struct Map {
  HdmapHeader header;
  PointLLH map_origin_point;
  std::vector<Crosswalk> crosswalk;
  std::vector<Junction> junction;
  std::vector<Lane> lane;
  std::vector<StopSign> stop_sign;
  std::vector<Signal> signal;
  std::vector<YieldSign> yield;
  std::vector<Overlap> overlap;
  std::vector<ClearArea> clear_area;
  std::vector<SpeedBump> speed_bump;
  std::vector<Road> road;
  std::vector<ParkingSpace> parking_space;
  std::vector<PNCJunction> pnc_junction;
  std::vector<RSU> rsu;
  std::vector<OpenSpace> open_space;
};

struct MapConfig {
  double look_forward_time_sec = 0.0;
  double look_forward_long_distance = 0.0;
  double look_forward_short_distance = 0.0;
  double look_backward_distance = 0.0;

  double replan_lateral_distance_threshold = 0.0;
  double replan_longitudinal_distance_threshold = 0.0;

  double default_lane_width = 0.0;
};

} // namespace PublishData


namespace boost {
namespace serialization {

template<class Archive>
void serialize(Archive & ar, PublishData::HdmapHeader &header,
            const unsigned int version) {
    ar & header.version;
    ar & header.date;
    ar & header.district;
    ar & header.generation;
    ar & header.rev_major;
    ar & header.rev_minor;
    ar & header.vendor;
    ar & header.projection;
    ar & header.left;
    ar & header.top;
    ar & header.right;
    ar & header.bottom;
}

template<class Archive>
void serialize(Archive & ar, PublishData::Map &map,
            const unsigned int version) {
    ar & map.header;
    ar & map.map_origin_point;
    ar & map.crosswalk;
    ar & map.junction;
    ar & map.lane;
    ar & map.stop_sign;
    ar & map.signal;
    ar & map.yield;
    ar & map.overlap;
    ar & map.clear_area;
    ar & map.speed_bump;
    ar & map.road;
    ar & map.parking_space;
    ar & map.pnc_junction;
    ar & map.rsu;
    ar & map.open_space;
}

template<class Archive>
void serialize(Archive & ar, PublishData::MapConfig &config,
            const unsigned int version) {
    ar & config.look_forward_time_sec;
    ar & config.look_forward_long_distance;
    ar & config.look_forward_short_distance;
    ar & config.look_backward_distance;
    ar & config.replan_lateral_distance_threshold;
    ar & config.replan_longitudinal_distance_threshold;
    ar & config.default_lane_width;
}
}
}

#endif // HDMAP_PUBLISH_H_