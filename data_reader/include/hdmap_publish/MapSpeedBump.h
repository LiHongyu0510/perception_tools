#ifndef MAP_SPEED_BUMP_H_
#define MAP_SPEED_BUMP_H_

#include <vector>

#include "../CommonPublish.h"
#include "MapGeometry.h"

namespace PublishData {

// A junction is the junction at-grade of two or more roads crossing.
struct SpeedBump{
  Id id;
  bool is_rules = true;
  std::vector<Id> overlap_id;
  std::vector<Curve> position;
};

} // namespace PublishData


namespace boost {
namespace serialization {

template<class Archive>
void serialize(Archive & ar, PublishData::SpeedBump &speedBump,
            const unsigned int version) {
    ar & speedBump.id;
    ar & speedBump.is_rules;
    ar & speedBump.overlap_id;
    ar & speedBump.position;
}

}
}


#endif // MAP_SPEED_BUMP_H_

