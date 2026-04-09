#ifndef MAP_CROSSWALK_H_
#define MAP_CROSSWALK_H_

#include <vector>

#include "../CommonPublish.h"
#include "MapGeometry.h"

namespace PublishData {

// Crosswalk is a place designated for pedestrians to cross a road.
struct Crosswalk{
  Id id;
  bool is_rules = true;
  Polygon polygon;
  std::vector<Id> overlap_id;
};

}  // namespace PublishData

namespace boost {
namespace serialization {

template<class Archive>
void serialize(Archive & ar, PublishData::Crosswalk &clearArea,
            const unsigned int version) {
    ar & clearArea.id;
    ar & clearArea.is_rules;
    ar & clearArea.polygon;
    ar & clearArea.overlap_id;
}

}
}

#endif // MAP_CROSSWALK_H_

