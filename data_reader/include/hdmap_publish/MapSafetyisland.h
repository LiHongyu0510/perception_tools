#ifndef MAPSAFETYISLAND_H
#define MAPSAFETYISLAND_H
#include <vector>

#include "../CommonPublish.h"
#include "MapGeometry.h"
#include "MapJunction.h"

namespace PublishData {

struct Safetyisland{
   Id id;
   bool is_rules = true;
   Polygon polygon;
   std::vector<Id> overlap_id;
   std::vector<Connection> connections;
   std::vector<Obstacle> obstacles; //expend unstructured map safetyisland
};

}  // namespace PublishData


namespace boost {
namespace serialization {

template<class Archive>
void serialize(Archive & ar, PublishData::Safetyisland &saf,
            const unsigned int version) {
    ar & saf.id;
    ar & saf.is_rules;
    ar & saf.polygon;
    ar & saf.overlap_id;
    ar & saf.connections;
    ar & saf.obstacles;
}

}
}

#endif // MAPSAFETYISLAND_H
