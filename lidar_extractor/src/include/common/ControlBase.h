#ifndef CONTROL_BASE_H
#define CONTROL_BASE_H
#include <boost/serialization/vector.hpp>
#include <boost/archive/text_oarchive.hpp>
#include <boost/archive/text_iarchive.hpp>
#include <boost/archive/binary_iarchive.hpp>
#include <boost/archive/binary_oarchive.hpp>
#include <string>
#include <sstream>
#include <fstream>
#include <utility>
#include <string>

namespace PublishData
{

    // using namespace std;
/*
    struct SimplePIDDebug
    {
        double lateral_error;                        // 3
        double lat_speed_error;                      // 4
        double ref_heading;                          // 5
        double heading;                              // 6
        double heading_error;                        // 7
        float heading_error_rate;                    // 8
        double lateral_error_rate;                   // 9
        float curvature;                             // 10
        float steer_angle;                           // 11
        float steer_angle_feedforward;               // 12
        float steer_angle_lateral_contribution;      // 13
        float steer_angle_lateral_rate_contribution; // 14
        float steer_angle_heading_contribution;      // 15
        float steer_angle_heading_rate_contribution; // 16
        float steer_angle_feedback;                  // 17
        float steering_position;                     // 18
        double ref_x;                                // 19
        double ref_y;                                // 20
        double ref_kappa;                            // 21
        double ref_x_speed;                          // 22
        double ref_y_speed;                          // 23
        double ref_heading_rate;                     // 24
        double ref_acc_overload;                     // 25 *
        float ref_heading_rate_ave;                  // 26 *
        float ref_y_speed_ave;                       // 27
        float pitch_bk;                              // 28
        float roll_bk;                               // 29
        float yaw_bk;                                // 30
        float x_test;                                // 31
        float y_test;                                // 32
        float head_bk_b;                             // 33
        float x_loctoplan;                           // 34
        float y_loctoplan;                           // 35
        float gyroZ_loc;                             // 36
        float velEast_loctoplan;                     // 37
        float velNorth_loctoplan;                    // 38
        int index_plan;                              // 39
        float s_Dist;                                // 40
        double dx;                                   // 41
        double dy;                                   // 42
        double ddx;                                  // 43
        double ddy;                                  // 44
        float one_y;                                 // 45
        float two_y;                                 // 46
        float one_dy;                                // 47
        float one_ddy;                               // 48
        float two_dy;                                // 49
        float two_ddy;                               // 50
        float x_speed;                               // 51
        float y_speed;                               // 52
        float t_match;                               // 53
        float diff_match;                            // 54
        float steer_angle_limited;                   // 55
        float station_reference;                     // 56
        double station_error;                        // 57
        double speed_reference;                      // 58
        double speed_error;                          // 59
        double acceleration_reference;               // 60
        float station_feedback;                      // 61
        float speed_feedback;                        // 62 *
        float x_diff;                                // 63
        float y_diff;                                // 64
        float speed_lookup;                          // 65
        double x_loc;                                // 66
        double y_loc;                                // 67
        double z_loc;                                // 68
        double yaw_loc;                              // 69
        double yaw_rate_loc;                         // 70
        double velEast_loc;                          // 71
        double velNorth_loc;                         // 72
    };
*/
    struct ControlCmd
    {
        virtual ~ControlCmd() = default;
    };

    struct VehicleStatus
    {
        virtual ~VehicleStatus() = default;
    };
} // end namespace PublishData

#endif // CONTROL_BASE_H