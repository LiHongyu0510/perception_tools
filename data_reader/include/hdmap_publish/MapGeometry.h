#ifndef MAP_GEOMETRY_H_
#define MAP_GEOMETRY_H_

#include <vector>

#include "../CommonPublish.h"

namespace PublishData {

// Polygon, not necessary convex.
struct Polygon {
    std::vector<PointLLH> point_llh; // lon lat and height
    std::vector<Point3D> point_xyz; // map coordinate
};

// Straight line segment.
struct LineSegment {
    std::vector<PointLLH> point_llh; // lon lat and height
    std::vector<Point3D> point_xyz; // map coordinate
};

// Generalization of a line.
struct CurveSegment {
    LineSegment line_segment;
    double s = 0.0; // start position
    PointLLH start_position_llh; // start position lon lat and height
    Point3D start_position_xyz; // start position map coordinate
    double heading = 0.0; // start orientation 
    double length = 0.0;
};

// An object similar to a line but that need not be straight.
struct Curve {
    std::vector<CurveSegment> segment;
};

} // namespace PublishData

namespace boost {
namespace serialization {

template<class Archive>
void serialize(Archive & ar, PublishData::Polygon &polygon,
            const unsigned int version) {
    ar & polygon.point_llh;
    ar & polygon.point_xyz;
}

template<class Archive>
void serialize(Archive & ar, PublishData::LineSegment &lineSegment,
            const unsigned int version) {
    ar & lineSegment.point_llh;
    ar & lineSegment.point_xyz;
}

template<class Archive>
void serialize(Archive & ar, PublishData::CurveSegment &curveSegment,
            const unsigned int version) {
    ar & curveSegment.line_segment;
    ar & curveSegment.s;
    ar & curveSegment.start_position_llh;
    ar & curveSegment.start_position_xyz;
    ar & curveSegment.heading;
    ar & curveSegment.length;
}

template<class Archive>
void serialize(Archive & ar, PublishData::Curve &curve,
            const unsigned int version) {
    ar & curve.segment;
}

}
}

#endif // MAP_GEOMETRY_H_

