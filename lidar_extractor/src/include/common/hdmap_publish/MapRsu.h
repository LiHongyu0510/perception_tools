#ifndef MAP_RSU_H_
#define MAP_RSU_H_

#include <vector>

#include "../CommonPublish.h"

namespace PublishData {

// 路侧单元(Road Side Unit)
struct RSU {
  Id id;
  Id junction_id;
  std::vector<Id> overlap_id;
};

} // namespace PublishData


namespace boost {
namespace serialization {

template<class Archive>
void serialize(Archive & ar, PublishData::RSU &rsu,
            const unsigned int version) {
    ar & rsu.id;
    ar & rsu.junction_id;
    ar & rsu.overlap_id;
}

}
}
#endif // MAP_RSU_H_