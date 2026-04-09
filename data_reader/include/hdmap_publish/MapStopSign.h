#ifndef MAP_STOP_SIGN_H_
#define MAP_STOP_SIGN_H_

#include <vector>

#include "../CommonPublish.h"
#include "MapGeometry.h"

namespace PublishData {

// A stop sign is a traffic sign to notify drivers that they must stop before
// proceeding.
struct StopSign {
  Id id;
  bool is_rules = true;
  std::vector<Curve> stop_line;
  std::vector<Id> overlap_id;

  enum StopType {
    UNKNOWN = 0,
    ONE_WAY,
    TWO_WAY,
    THREE_WAY,
    FOUR_WAY,
    ALL_WAY
  };
   StopType type = StopType::UNKNOWN;
};

}  // namespace PublishData


namespace boost {
namespace serialization {

template<class Archive>
void serialize(Archive & ar, PublishData::StopSign &sign,
            const unsigned int version) {
    ar & sign.id;
    ar & sign.is_rules;
    ar & sign.stop_line;
    ar & sign.overlap_id;
    ar & sign.type;
}

}
}

#endif // MAP_STOP_SIGN_H_

