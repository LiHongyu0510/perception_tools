#ifndef GARBAGE_RECOGNIZE_H_
#define GARBAGE_RECOGNIZE_H_

#include <vector>

#include "include/CommonPublish.h"

namespace PublishData {

enum GarbageType{
  UNKNOWN_WASTE = 0,
  LEAF,
  PEEL,
  WASTE_PAPER,
  WASTE_BOTTLE,
  PLASTIC_BAG
};

struct Garbage{
  int32_t id;
  bool in_map;
  Point3D position_xyz;
  PointENU position_utm;
  std::vector<Point3D> polygons_xyz;
  std::vector<PointENU> polygons_utm;
  double  confidence = 0.0;
  double  density = 0.0;
  double  length = 0.0;
  double  width = 0.0;
  double  yaw = 0.0;
  double  tracking_time = 0.0;
  GarbageType garbage_type = UNKNOWN_WASTE;

  size_t CalculateMemorySize() const {
      size_t size = 0;

      size += sizeof(id);
      size += sizeof(position_utm);
      size += sizeof(position_xyz);
      size += sizeof(length);
      size += sizeof(width);
      size += sizeof(tracking_time);
      size += sizeof(confidence);
      size += sizeof(density);
      size += sizeof(yaw);
      size += sizeof(garbage_type);

      size += sizeof(polygons_utm) + (polygons_utm.capacity() * sizeof(PointENU));
      size += sizeof(polygons_xyz) + (polygons_xyz.capacity() * sizeof(Point3D));

      return size;
  }
};

struct CleanTarget{
  uint64_t timestamp = 0; // ms
  uint64_t frame_id = 0;
  std::vector<Garbage> garbages;
};

} // namespace PublishData

namespace boost {
namespace serialization {

    template<class Archive>
    void serialize(Archive & ar, PublishData::Garbage & garbage,
                    const unsigned int version) {
        ar & garbage.id;
        ar & garbage.in_map;
        ar & garbage.position_xyz;
        ar & garbage.position_utm;
        ar & garbage.polygons_xyz;
        ar & garbage.polygons_utm;
        ar & garbage.confidence;
        ar & garbage.density;
        ar & garbage.length;
        ar & garbage.width;
        ar & garbage.yaw;
        ar & garbage.tracking_time;
        ar & garbage.garbage_type;
    }

    template<class Archive>
    void serialize(Archive & ar, PublishData::CleanTarget & clean_target,
                    const unsigned int version) {
        ar & clean_target.timestamp;
        ar & clean_target.frame_id;
        ar & clean_target.garbages;
    }

}
}

#endif // GARBAGE_RECOGNIZE_H_
