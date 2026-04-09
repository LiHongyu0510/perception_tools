#ifndef MAP_OVERLAP_H_
#define MAP_OVERLAP_H_

#include <vector>

#include "../CommonPublish.h"
#include "MapGeometry.h"

namespace PublishData {

struct LaneOverlapInfo {
  double start_s = 0.0; // position (s-coordinate)
  double end_s = 0.0; // position (s-coordinate)
  bool is_merge = false;

  Id region_overlap_id;
};

struct SignalOverlapInfo {
  double start_s = 0.0; // position (s-coordinate)
  double end_s = 0.0; // position (s-coordinate)
  bool is_merge = false;

  Id region_overlap_id;
};

struct StopSignOverlapInfo {
  double start_s = 0.0; // position (s-coordinate)
  double end_s = 0.0; // position (s-coordinate)
  bool is_merge = false;

  Id region_overlap_id;
};

struct CrosswalkOverlapInfo {
  double start_s = 0.0; // position (s-coordinate)
  double end_s = 0.0; // position (s-coordinate)
  bool is_merge = false;

  Id region_overlap_id;
};

struct JunctionOverlapInfo {
  double start_s = 0.0; // position (s-coordinate)
  double end_s = 0.0; // position (s-coordinate)
  bool is_merge = false;

  Id region_overlap_id;
};

struct YieldOverlapInfo {
  double start_s = 0.0; // position (s-coordinate)
  double end_s = 0.0; // position (s-coordinate)
  bool is_merge = false;

  Id region_overlap_id;
};

struct ClearAreaOverlapInfo {
  double start_s = 0.0; // position (s-coordinate)
  double end_s = 0.0; // position (s-coordinate)
  bool is_merge = false;

  Id region_overlap_id;
};

struct SpeedBumpOverlapInfo {
  double start_s = 0.0; // position (s-coordinate)
  double end_s = 0.0; // position (s-coordinate)
  bool is_merge = false;

  Id region_overlap_id;
};

struct StopLineOverlapInfo {
  double start_s = 0.0; // position (s-coordinate)
  double end_s = 0.0; // position (s-coordinate)
  bool is_merge = false;

  Id region_overlap_id;
};


struct ParkingSpaceOverlapInfo {
  double start_s = 0.0; // position (s-coordinate)
  double end_s = 0.0; // position (s-coordinate)
  bool is_merge = false;

  Id region_overlap_id;
};

struct PNCJunctionOverlapInfo {
  double start_s = 0.0; // position (s-coordinate)
  double end_s = 0.0; // position (s-coordinate)
  bool is_merge = false;

  Id region_overlap_id;
};

struct RegionOverlapInfo {
  Id id;
  std::vector<Polygon> polygon;
};

// Information about one object in the overlap.
struct ObjectOverlapInfo {
  Id id ;

  LaneOverlapInfo lane_overlap_info;
  SignalOverlapInfo signal_overlap_info;
  StopSignOverlapInfo stop_sign_overlap_info;
  CrosswalkOverlapInfo crosswalk_overlap_info;
  JunctionOverlapInfo junction_overlap_info;
  YieldOverlapInfo yield_sign_overlap_info;
  ClearAreaOverlapInfo clear_area_overlap_info;
  SpeedBumpOverlapInfo speed_bump_overlap_info;
  StopLineOverlapInfo stop_line_overlap_info;
  ParkingSpaceOverlapInfo parking_space_overlap_info;
  PNCJunctionOverlapInfo pnc_junction_overlap_info;
};

// Here, the "overlap" includes any pair of objects on the map
// (e.g. lanes, junctions, and crosswalks).
struct Overlap {
  Id id;

  // Information about one overlap, include all overlapped objects.
  std::vector<ObjectOverlapInfo> object;
  std::vector<RegionOverlapInfo> region_overlap;
};

}  // namespace PublishData


namespace boost {
namespace serialization {

template<class Archive>
void serialize(Archive & ar, PublishData::LaneOverlapInfo &info,
            const unsigned int version) {
    ar & info.start_s;
    ar & info.end_s;
    ar & info.is_merge;
    ar & info.region_overlap_id;
}

template<class Archive>
void serialize(Archive & ar, PublishData::SignalOverlapInfo &info,
            const unsigned int version) {
    ar & info.start_s;
    ar & info.end_s;
    ar & info.is_merge;
    ar & info.region_overlap_id;
}

template<class Archive>
void serialize(Archive & ar, PublishData::StopSignOverlapInfo &info,
            const unsigned int version) {
    ar & info.start_s;
    ar & info.end_s;
    ar & info.is_merge;
    ar & info.region_overlap_id;
}

template<class Archive>
void serialize(Archive & ar, PublishData::CrosswalkOverlapInfo &info,
            const unsigned int version) {
    ar & info.start_s;
    ar & info.end_s;
    ar & info.is_merge;
    ar & info.region_overlap_id;
}

template<class Archive>
void serialize(Archive & ar, PublishData::JunctionOverlapInfo &info,
            const unsigned int version) {
    ar & info.start_s;
    ar & info.end_s;
    ar & info.is_merge;
    ar & info.region_overlap_id;
}

template<class Archive>
void serialize(Archive & ar, PublishData::YieldOverlapInfo &info,
            const unsigned int version) {
    ar & info.start_s;
    ar & info.end_s;
    ar & info.is_merge;
    ar & info.region_overlap_id;
}

template<class Archive>
void serialize(Archive & ar, PublishData::ClearAreaOverlapInfo &info,
            const unsigned int version) {
    ar & info.start_s;
    ar & info.end_s;
    ar & info.is_merge;
    ar & info.region_overlap_id;
}

template<class Archive>
void serialize(Archive & ar, PublishData::SpeedBumpOverlapInfo &info,
            const unsigned int version) {
    ar & info.start_s;
    ar & info.end_s;
    ar & info.is_merge;
    ar & info.region_overlap_id;
}

template<class Archive>
void serialize(Archive & ar, PublishData::StopLineOverlapInfo &info,
            const unsigned int version) {
    ar & info.start_s;
    ar & info.end_s;
    ar & info.is_merge;
    ar & info.region_overlap_id;
}

template<class Archive>
void serialize(Archive & ar, PublishData::ParkingSpaceOverlapInfo &info,
            const unsigned int version) {
    ar & info.start_s;
    ar & info.end_s;
    ar & info.is_merge;
    ar & info.region_overlap_id;
}

template<class Archive>
void serialize(Archive & ar, PublishData::PNCJunctionOverlapInfo &info,
            const unsigned int version) {
    ar & info.start_s;
    ar & info.end_s;
    ar & info.is_merge;
    ar & info.region_overlap_id;
}

template<class Archive>
void serialize(Archive & ar, PublishData::RegionOverlapInfo &info,
            const unsigned int version) {
    ar & info.id;
    ar & info.polygon;
}

template<class Archive>
void serialize(Archive & ar, PublishData::ObjectOverlapInfo &info,
            const unsigned int version) {
    ar & info.id;
    ar & info.lane_overlap_info;
    ar & info.signal_overlap_info;
    ar & info.stop_sign_overlap_info;
    ar & info.crosswalk_overlap_info;
    ar & info.junction_overlap_info;
    ar & info.yield_sign_overlap_info;
    ar & info.clear_area_overlap_info;
    ar & info.speed_bump_overlap_info;
    ar & info.parking_space_overlap_info;
    ar & info.pnc_junction_overlap_info;
}

template<class Archive>
void serialize(Archive & ar, PublishData::Overlap &overlap,
            const unsigned int version) {
    ar & overlap.id;
    ar & overlap.object;
    ar & overlap.region_overlap;
}

}
}


#endif // MAP_OVERLAP_H_

