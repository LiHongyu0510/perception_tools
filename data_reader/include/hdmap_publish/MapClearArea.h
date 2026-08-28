#ifndef MAP_CLEAR_AREA_H_
#define MAP_CLEAR_AREA_H_

#include <vector>

#include "../CommonPublish.h"
#include "MapGeometry.h"

namespace PublishData {

// A clear area means in which stopping car is prohibited
struct ClearArea {
  Id id;
  bool is_rules = true;
  std::vector<Id> overlap_id;
  Polygon polygon;
};

}  // namespace PublishData

namespace boost {
namespace serialization {

template<class Archive>
void serialize(Archive & ar, PublishData::ClearArea &clearArea,
            const unsigned int version) {
    ar & clearArea.id;
    ar & clearArea.is_rules;
    ar & clearArea.overlap_id;
    ar & clearArea.polygon;
}

}
}

#endif // MAP_CLEAR_AREA_H_