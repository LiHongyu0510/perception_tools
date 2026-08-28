#ifndef MAP_PNC_JUNCTION_H_
#define MAP_PNC_JUNCTION_H_

#include <vector>

#include "../CommonPublish.h"
#include "MapGeometry.h"
#include "MapJunction.h"
namespace PublishData {

// A junction is the junction at-grade of two or more roads crossing.
struct HdmapPassage
{
  Id id;
  std::vector<Id> signal_id;
  std::vector<Id> yield_id;
  std::vector<Id> stop_sign_id;
  std::vector<Id> lane_id;

  enum PassageType {
    UNKNOWN = 0,
    ENTRANCE = 1,
    EXIT = 2,
  };
  PassageType type = PassageType::UNKNOWN;
};


struct PassageGroup{
  Id id;
  std::vector<HdmapPassage> passage;
};

struct PNCJunction{
  Id id;
  bool is_rules;
  Polygon polygon;
  std::vector<Id> overlap_id;
  std::vector<PassageGroup> passage_group;
  std::vector<Connection> connections;
  Curve position;
};

}  // namespace PublishData


namespace boost {
namespace serialization {

template<class Archive>
void serialize(Archive & ar, PublishData::HdmapPassage &passage,
            const unsigned int version) {
    ar & passage.id;
    ar & passage.signal_id;
    ar & passage.yield_id;
    ar & passage.stop_sign_id;
    ar & passage.lane_id;
    ar & passage.type;
}

template<class Archive>
void serialize(Archive & ar, PublishData::PassageGroup &passageGroup,
            const unsigned int version) {
    ar & passageGroup.id;
    ar & passageGroup.passage;
}

template<class Archive>
void serialize(Archive & ar, PublishData::PNCJunction &pncJun,
            const unsigned int version) {
    ar & pncJun.id;
    ar & pncJun.is_rules;
    ar & pncJun.polygon;
    ar & pncJun.overlap_id;
    ar & pncJun.passage_group;
}

}
}
#endif // MAP_PNC_JUNCTION_H_

