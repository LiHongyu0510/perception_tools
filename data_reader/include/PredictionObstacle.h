#ifndef PREDICTION_OBSTACLE_H_
#define PREDICTION_OBSTACLE_H_

#include <string>
#include <vector>

#include "include/CommonPublish.h"
#include "include/perception_publish/PerceptionObstacle.h"

namespace PublishData {

// estimated obstacle intent
struct ObstacleIntent {
  enum Type {
    UNKNOWN = 0,
    STOP = 1,
    STATIONARY = 2,
    MOVING = 3,
    CHANGE_LANE = 4,
    LOW_ACCELERATION = 5,
    HIGH_ACCELERATION = 6,
    LOW_DECELERATION = 7,
    HIGH_DECELERATION = 8
  };
  Type type =  UNKNOWN;
};

struct ObstaclePriority {
  enum Priority {
    CAUTION = 0,
    NORMAL ,
    IGNORE
  };
  Priority priority ;//25 [default ;//NORMAL];
};

// self driving car intent
struct Intent {
  enum Type {
    UNKNOWN = 0,
    STOP = 1,
    CRUISE = 2,
    CHANGE_LANE = 3
  };
  Type type = UNKNOWN;
};

struct  Scenario {
  enum Type {
    UNKNOWN = 0,
    CRUISE = 1000,
    CRUISE_URBAN = 1001,
    CRUISE_HIGHWAY = 1002,
    JUNCTION = 2000,
    JUNCTION_TRAFFIC_LIGHT = 2001,
    JUNCTION_STOP_SIGN = 2002,
  };
   Type type = UNKNOWN;
   Id junction_id;
};

struct PredictionObstacle {
  //1. perception obstacle
  PerceptionObstacle perception_obstacle;
  //2. GPS time in ms
  uint64_t timestamp = 0;
  //3. the length of the time for this prediction (e.g. 10s)
  double predicted_period = 0.0;
  //4. can have multiple trajectories per obstacle
  std::vector<Trajectory> trajectory;
  //5. estimated obstacle intent
  ObstacleIntent intent;
  //6.
  ObstaclePriority priority;
  //7.
  bool is_static = false;
};

 struct PredictionObstacles {
  //1.timestamp is included in header
  Header header;

  //2. make prediction for multiple obstacles
  std::vector<PredictionObstacle> prediction_obstacles;
  int32_t prediction_obstacle_num = 0;

  //3. perception error code
  ErrorCode perception_error_code;

  //4. start timestamp
  uint64_t start_timestamp = 0;

  //5. end timestamp
  uint64_t end_timestamp = 0;

  //6. self driving car intent
  Intent intent;

  //7. Scenario
  Scenario scenario;
};

}  // namespace PublishData

namespace boost {
namespace serialization {

template<class Archive>
void serialize(Archive & ar, PublishData::ObstacleIntent &obs_intent,
            const unsigned int version) {
    ar & obs_intent.type;
}

template<class Archive>
void serialize(Archive & ar, PublishData::ObstaclePriority &obs_priority,
            const unsigned int version) {
    ar & obs_priority.priority;
}


template<class Archive>
void serialize(Archive & ar, PublishData::Intent &intent,
        const unsigned int version) {
    ar & intent.type;
}

template<class Archive>
void serialize(Archive & ar, PublishData::Scenario & scenario,
            const unsigned int version) {
    ar & scenario.type;
    ar & scenario.junction_id;
}

template<class Archive>
void serialize(Archive & ar, PublishData::PredictionObstacle  & prediction_obstacle,
            const unsigned int version) {
    ar & prediction_obstacle.perception_obstacle;
    ar & prediction_obstacle.timestamp;
    ar & prediction_obstacle.predicted_period;
    ar & prediction_obstacle.trajectory;
    ar & prediction_obstacle.intent;
    ar & prediction_obstacle.priority;
    ar & prediction_obstacle.is_static;
}

template<class Archive>
void serialize(Archive & ar, PublishData::PredictionObstacles& prediction_obstacles,
            const unsigned int version) {
    ar & prediction_obstacles.header;
    ar & prediction_obstacles.prediction_obstacles;
    ar & prediction_obstacles.prediction_obstacle_num;
    ar & prediction_obstacles.perception_error_code;
    ar & prediction_obstacles.start_timestamp;
    ar & prediction_obstacles.end_timestamp;
    ar & prediction_obstacles.intent;
    ar & prediction_obstacles.scenario;
}

}
}

#endif // PREDICTION_OBSTACLE_H_


