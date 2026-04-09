#ifndef MAP_YIELD_H_
#define MAP_YIELD_H_

#include <vector>

#include "../CommonPublish.h"
#include "MapGeometry.h"

namespace PublishData {

// A junction is the junction at-grade of two or more roads crossing.
struct YieldSign{
   Id id ;
   bool is_rules = true;
   std::vector<Curve> stop_line ;
   std::vector<Id> overlap_id ;
};

}  // namespace PublishData

namespace boost {
namespace serialization {

template<class Archive>
void serialize(Archive & ar, PublishData::YieldSign &sign,
            const unsigned int version) {
    ar & sign.id;
    ar & sign.is_rules;
    ar & sign.stop_line;
    ar & sign.overlap_id;
}

}
}

#endif // MAP_YIELD_H_

