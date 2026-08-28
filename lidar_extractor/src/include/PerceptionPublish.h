#ifndef PERCEPTIONPUBLISH_H
#define PERCEPTIONPUBLISH_H

#include "common/PredictionObstacle.h"
#include "common/perception_publish/TrafficLightDetection.h"
#include "common/perception_publish/GarbageRecognize.h"

namespace PublishData {
    
struct PerceptionOutput{
    PredictionObstacles obstacles;
    TrafficLightDetection traffic_light;
    CleanTarget trash;
};
}

namespace boost {
namespace serialization {

template<class Archive>
void serialize(Archive & ar, PublishData::PerceptionOutput& perception_output, const unsigned int version) {
    ar & perception_output.obstacles;
    ar & perception_output.traffic_light;
    ar & perception_output.trash;
}

}
}

#endif //PERCEPTIONPUBLISH_H
