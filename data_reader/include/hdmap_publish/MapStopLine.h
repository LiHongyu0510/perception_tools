#ifndef _MAP_STOP_LINE_H_
#define _MAP_STOP_LINE_H_

#include <vector>
#include "../CommonPublish.h"
#include "MapGeometry.h"

namespace PublishData {
struct StopLine {
  Id id;
  bool is_rules = true;
  Curve curve;
  std::vector<Id> overlap_id;
};
}   // namespace PublishData

namespace boost {
namespace serialization {

template<class Archive>
void serialize(Archive & ar, PublishData::StopLine &line,
            const unsigned int version) {
    ar & line.id;
    ar & line.is_rules;
    ar & line.curve;
    ar & line.overlap_id;
}
}   // namespace serialization
}   // namespace boost

#endif // _MAP_STOP_LINE_H_
