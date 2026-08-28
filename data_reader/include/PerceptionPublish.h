#ifndef PERCEPTIONPUBLISH_H
#define PERCEPTIONPUBLISH_H

#include "include/PredictionObstacle.h"
#include "include/perception_publish/TrafficLightDetection.h"
#include "include/perception_publish/GarbageRecognize.h"
#include "boost/serialization/map.hpp"
#include "include/MSFLPublish.h"

namespace PublishData {
struct PerceptionOutput{
    PredictionObstacles obstacles;
    TrafficLightDetection traffic_light;
    CleanTarget trash;
};

struct PerceptionRecord{
    MSFLoutput msfl_output;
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
        void serialize(Archive &ar, PublishData::PerceptionOutput & perception_output, const unsigned int version)
        {
            ar & perception_output.obstacles;
            ar & perception_output.traffic_light;
            ar & perception_output.trash;
        }

        template<class Archive>
        void serialize(Archive & ar, PublishData::PerceptionRecord& perception_record, const unsigned int version) {
            ar & perception_record.msfl_output;
            ar & perception_record.images_timer;
            ar & perception_record.lidars_timer;
            ar & perception_record.signal_id;
            ar & perception_record.msfl_timer;
            ar & perception_record.output;
        }
    }
};

#endif //PERCEPTIONPUBLISH_H
