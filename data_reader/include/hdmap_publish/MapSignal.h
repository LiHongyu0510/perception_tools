#ifndef MAP_SIGNAL_H_
#define MAP_SIGNAL_H_

#include <vector>

#include "../CommonPublish.h"
#include "MapGeometry.h"
#include "MapCrossWalk.h"

namespace PublishData {

struct Subsignal {
  enum SubsignalType {
    UNKNOWN = 1,
    CIRCLE = 2,
    ARROW_LEFT = 3,
    ARROW_FORWARD = 4,
    ARROW_RIGHT = 5,
    ARROW_LEFT_AND_FORWARD = 6,
    ARROW_RIGHT_AND_FORWARD = 7,
    ARROW_U_TURN = 8
  };

  Id id;
  SubsignalType type  = SubsignalType::UNKNOWN;

  // Location of the center of the bulb.
  PointLLH location_llh;
  Point3D location_xyz; // map coordinate
};

struct SignInfo {
  enum Type {
    None = 0,
    NO_RIGHT_TURN_ON_RED = 1
  };

   Type type = Type::None;
};

struct Signal {

  enum SignalType {
    UNKNOWN = 1,
    MIX_2_HORIZONTAL = 2,
    MIX_2_VERTICAL = 3,
    MIX_3_HORIZONTAL = 4,
    MIX_3_VERTICAL = 5,
    SINGLE = 6
  };

  Id id ;
  bool is_rules = true;
  Polygon boundary ;
  std::vector<Subsignal> subsignal ;
  // TODO: add orientation. now no data support.
  std::vector<Id> overlap_id ;
  SignalType type = SignalType::UNKNOWN;
  std::vector<Curve> stop_line; // stop line
  // std::vector<Crosswalk> cross_walk;
  Crosswalk cross_walk;
  std::vector<SignInfo> sign_info;
};

}  // namespace PublishData


namespace boost {
namespace serialization {

template<class Archive>
void serialize(Archive & ar, PublishData::Subsignal &subSignal,
            const unsigned int version) {
    ar & subSignal.id;
    ar & subSignal.type;
    ar & subSignal.location_llh;
    ar & subSignal.location_xyz;
}

template<class Archive>
void serialize(Archive & ar, PublishData::SignInfo &info,
            const unsigned int version) {
    ar & info.type;
}

template<class Archive>
void serialize(Archive & ar, PublishData::Signal &signal,
            const unsigned int version) {
    ar & signal.id;
    ar & signal.is_rules;
    ar & signal.boundary;
    ar & signal.subsignal;
    ar & signal.overlap_id;
    ar & signal.type;
    ar & signal.stop_line;
    ar & signal.cross_walk;
    ar & signal.sign_info;
}

}
}


#endif // MAP_SIGNAL_H_
