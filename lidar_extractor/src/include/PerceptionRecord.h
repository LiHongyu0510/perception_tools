#ifndef PERCEPTIONRECORD_H
#define PERCEPTIONRECORD_H

#include <boost/serialization/map.hpp>
#include "PerceptionPublish.h"


namespace PublishData {

struct PerceptionRecord{
    std::map<int, unsigned long long> images_timer;
    std::map<int, unsigned long long> lidars_timer;
    std::string signal_id;
    unsigned long long msfl_timer;

    PerceptionOutput output;
};

}

namespace boost {
namespace serialization {

template<class Archive>
void serialize(Archive & ar, PublishData::PerceptionRecord& perception_record, const unsigned int version) {
    ar & perception_record.images_timer;
    ar & perception_record.lidars_timer;
    ar & perception_record.signal_id;
    ar & perception_record.msfl_timer;
    ar & perception_record.output;
}
}
}

#endif //PERCEPTIONRECORD_H
