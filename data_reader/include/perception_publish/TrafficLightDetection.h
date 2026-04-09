#ifndef TRAFFIC_LIGHT_DETECTION_H_
#define TRAFFIC_LIGHT_DETECTION_H_

#include <vector>
#include "include/CommonPublish.h"

namespace PublishData {

//to plan
enum Label {
  BACKGROUND = 0,
  TRASH = 1,
  OBSTACLE = 2, 
  TRAFFIC_LIGHT = 3
};

struct BBox {
  int32_t xmin = 0.0;  // in pixels.
  int32_t ymin = 0.0;  // in pixels.
  int32_t xmax = 0.0;  // in pixels.
  int32_t ymax = 0.0;  // in pixels.
  double conf = 0.0;
  int32_t id = 0;   //for each object
  Label label;
  int32_t id_from_traffic_light_classifier = 0;  //for each traffic light blub type and color
};

enum Color {
  COLOR_UNKNOWN = 0,
  RED,
  YELLOW,
  GREEN,
  BLACK 
};

struct CameraParam
{
  int32_t exposure = 0;
  double analog_gain = 0.0;
  int16_t ae_target = 80;  // short int?
};

struct TrafficLightResult {
  Color color  = Color::COLOR_UNKNOWN;

  // Traffic light string-ID in the map data.
  std::string id;

  // How confidence about the detected results, between 0 and 1.
  double confidence = 0.0;

  // Duration of the traffic light since detected.
  double tracking_time = 0.0; // seconds

  // Is traffic blinking
  bool blink = false;

  // v2x traffic light remaining time.
  double remaining_time = 0.0; // seconds
};

struct TrafficLightDetection {
  Header header ;
  uint32_t frame_num;
  std::vector<TrafficLightResult> traffic_light;
  bool contain_lights = false;
  enum CameraID {
    CAMERA_FRONT_LONG = 0,
    CAMERA_FRONT_NARROW ,
    CAMERA_FRONT_SHORT ,
    CAMERA_FRONT_WIDE 
  };
  CameraID camera_id ;
};

enum SignType {
  standard_regular_10 = 0, standard_regular_20 = 1, standard_regular_30 = 2, standard_regular_40 = 3, standard_regular_50 = 4, standard_regular_60 = 5,
  standard_regular_70 = 6, standard_regular_80 = 7, standard_regular_90 = 8, standard_regular_100 = 9, standard_regular_110 = 10, standard_regular_120 = 11,
  standard_regular_130 = 12, standard_regular_140 = 13, standard_regular_end_restriction_of_number = 20,
  standard_electronic_10 = 28, standard_electronic_20 = 29, standard_electronic_30 = 30, standard_electronic_40 = 31, standard_electronic_50 = 32, standard_electronic_60 = 33,
  standard_electronic_70 = 34, standard_electronic_80 = 35, standard_electronic_90 = 36, standard_electronic_100 = 37, standard_electronic_110 = 38, standard_electronic_120 = 39,
  standard_electronic_130 = 40, standard_electronic_140 = 41, standard_electronic_end_restriction_of_number = 50,
  standard_regular_general_end_all_restriction = 64, standard_electronic_general_end_all_restriction = 65,
  standard_regular_5 = 100, standard_regular_15 = 101, standard_regular_25 = 102, standard_regular_35 = 103, standard_regular_45 = 104, standard_regular_55 = 105,
  standard_regular_65 = 106, standard_regular_75 = 107, standard_regular_85 = 108, standard_regular_95 = 109, standard_regular_105 = 110, standard_regular_115 = 111,
  standard_regular_125 = 112, standard_regular_135 = 113, standard_regular_145 = 114,
  standard_electronic_5 = 115, standard_electronic_15 = 116, standard_electronic_25 = 117, standard_electronic_35 = 118, standard_electronic_45 = 119, standard_electronic_55 = 120,
  standard_electronic_65 = 121, standard_electronic_75 = 122, standard_electronic_85 = 123, standard_electronic_95 = 124, standard_electronic_105 = 125, standard_electronic_115 = 126,
  standard_electronic_125 = 127, standard_electronic_135 = 128, standard_electronic_145 = 129,
  standard_regular_motorWay_begin = 171, standard_regular_end_of_MotorWay = 172, standard_regular_expressWay_begin = 173, standard_regular_end_of_ExpressWay = 174,
  standard_regular_Playground_area_begin = 175, stnadard_regular_End_of_playground_area = 176, standard_regular_no_passing_start = 200, standard_regular_end_of_no_passing = 201,
  standard_electronic_no_passing_start = 220, standard_electronic_end_of_no_passing = 221, No_sign_detected = 254, e_invalid_sign = 255
};

struct TrafficSignsRecognition {
  SignType sign_type;
  PointENU point_utm;
  Point3D point_xyz;
};

} // namespace PublishData


namespace boost {
namespace serialization {

template<class Archive>
void serialize(Archive & ar, PublishData::BBox & bbox,
                const unsigned int version) {
    ar & bbox.xmin;
    ar & bbox.ymin;
    ar & bbox.xmax;
    ar & bbox.ymax;
    ar & bbox.conf;
    ar & bbox.id;
    ar & bbox.label;
    ar & bbox.id_from_traffic_light_classifier;
}

template<class Archive>
void serialize(Archive & ar, PublishData::CameraParam & param,
                const unsigned int version) {
    ar & param.exposure;
    ar & param.analog_gain;
    ar & param.ae_target;
}

template<class Archive>
void serialize(Archive & ar, PublishData::TrafficLightResult & results,
                const unsigned int version) {
    ar & results.color;
    ar & results.id;
    ar & results.confidence;
    ar & results.tracking_time;
    ar & results.blink;
    ar & results.remaining_time;
}

template<class Archive>
void serialize(Archive & ar, PublishData::TrafficLightDetection & detection,
                const unsigned int version) {
    ar & detection.header;
    ar & detection.frame_num;
    ar & detection.traffic_light;
    ar & detection.contain_lights;
    ar & detection.camera_id;
}

template<class Archive>
void serialize(Archive & ar, PublishData::TrafficSignsRecognition & recognition,
                const unsigned int version) {
    ar & recognition.sign_type;
    ar & recognition.point_utm;
    ar & recognition.point_xyz;
}

}
}

#endif // TRAFFIC_LIGHT_DETECTION_H_
