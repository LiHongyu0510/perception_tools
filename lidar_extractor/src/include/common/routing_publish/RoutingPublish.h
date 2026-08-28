#ifndef ROUTING_PUBLISH_H_
#define ROUTING_PUBLISH_H_

#include <vector>
#include <string>
#include <set>
#include "../CommonPublish.h"
#include "../hdmap_publish/HdMapPublish.h"
#include "../ChassisPublish.h"
#include "../PredictionObstacle.h"
#include "../MSFLPublish.h"
#include "../planning_publish/PlanningDecision.h"
#include "RoutingCommon.h"
#include "TaskStatistics.h"
#include <boost/serialization/set.hpp>

namespace PublishData {

enum RoutingErrorCode {
     ROUTING_OK = 0,

     ROUTING_ERROR = 8000,
     ROUTING_ERROR_REQUEST = 8001,
     ROUTING_ERROR_RESPONSE = 8002,
     ROUTING_ERROR_NOT_READY = 8003,
     ROUTING_ERROR_MAP_TYPE_UNKNOW = 8004,
     ROUTING_ERROR_HYBRID_TOPO_PLAN_FAIL = 8005,
     ROUTING_ERROR_PATH_SPLICING_FAIL  = 8006,
     ROUTING_ERROR_UNSTRUCT_PLAN_FAIL  = 8007,
   // Routing_ccovering module error codes
     CCOVERING_ERROR_NO_TASK = 8500,
     COVERING_ERROR_STARTPOINT_OFF_MAP = 8501,
     CCOVERING_ERROR_STARTPOINT_PLAN_FAIL = 8502,
     CCOVERING_ERROR_STARTPOINT_IN_ILLEGAL_AREA = 8503,
     CCOVERING_ERROR_ENDPOINT_PLAN_FAIL = 8504,
     CCOVERING_ERROR_ENDPOINT_IN_ILLEGAL_AREA = 8505,
     CCOVERING_ERROR_STRUCTURED_PLAN_FAIL = 8506,
     CCOVERING_ERROR_SMOOTH_FAIL = 8507,
     CCOVERING_ERROR_MAP_TYPE_UNKNOW = 8508,
     CCOVERING_ERROR_CROSS_REGIONAL_PLAN_FAIL = 8509,
     CCOVERING_ERROR_WAYPOINT_EMPTY = 8510,
     CCOVERING_ERROR_USER_DESIGN_REGION_EMPTY = 8511,
     CCOVERING_ERROR_USER_DESIGN_START_IN_STRUCTURED = 8512,
     CCOVERING_ERROR_USER_DESIGN_START_PLAN_FAIL = 8513,
     CCOVERING_ERROR_USER_DESIGN_REGION_IN_STRUCTURED = 8514,
     CCOVERING_ERROR_USER_DESIGN_REGION_AND_S_DIFF = 8515,
     CCOVERING_ERROR_USER_DESIGN_CCPLAN_FAIL = 8516,
     CCOVERING_ERROR_USER_DESIGN_MAP_BUILD_FAIL = 8517,
     // Interrupt Task error code
     ROUTING_POWER_WARING = 8600,
     ROUTING_POWER_AND_GARBAGE_WARING = 8601,
     ROUTING_POWER_AND_WATER_WARING = 8602,
     ROUTING_POWER_AND_GARBAGE_AND_WATER_WARING = 8603,
     ROUTING_GARBAGE_WARING = 8610,
     ROUTING_GARBAGE_AND_POWER_WARING = 8611,
     ROUTING_GARBAGE_AND_WATER_WARING = 8612,
     ROUTING_GARBAGE_AND_POWER_AND_WATER_WARING = 8613,
     ROUTING_WATER_WARING = 8620,
     ROUTING_WATER_AND_POWER_WARING = 8621,
     ROUTING_WATER_AND_GARBAGE_WARING = 8622,
     ROUTING_WATER_AND_POWER_AND_WATER_WARING = 8623,
};

enum SmoothErrorCode {
    SMOOTH_OK = 8800,
    SMOOTH_INPUT_ERROR = 8801,
    SMOOTH_METHOD_ERROR = 8802,
    SMOOTH_BOUNDARY_CHECK_ERROR = 8803,
    SMOOTH_OBSTACE_CHECK_ERROR = 8804,
    SMOOTH_REFERENCE_LINE_ERROR = 8805,
};

struct RoutingStatus {
  RoutingErrorCode error_code = RoutingErrorCode::ROUTING_OK;
  std::string msg;
};

enum RoutingTaskType {
    ROUTING_TASK_UNDEFINED = 1,
    TASK_USER_DEFIND_SITE,        // 用户指定点
    TASK_USER_DEFINED_RECYCLING, // 垃圾站
    TASK_USER_DEFIND_CHARGING,   // 充电站
    TASK_USER_DEFIND_PARKING,    // 泊车位
    TASK_USER_DEFIND_WARTER_STATION,   // 补水站
    TASK_AUTO_SEARCH_RECYCLING,       // 自行搜索垃圾站
    TASK_AUTO_SEARCH_CHARGING,        // 自行搜索充电站
    TASK_AUTO_SEARCH_PARKING,        // 自行搜索泊车位
    TASK_AUTO_SEARCH_WARTER_STATION  // 自行搜索补水站
};

struct RoutingTaskTarget {
   std::vector<LaneWaypoint> target_info;          //TASK_USER_DEFIND类型时，读取此目标点信息，进行全局规划
   std::vector<ParkingSpace> parking_space_info;  // 其他类型时，可读取此信息获取自定义的垃圾、充电或泊车位轮廓信息
};

struct RoutingTask{
    std::vector<std::pair<RoutingTaskType,RoutingTaskTarget >> task_type_waypoints; // 带任务属性的任务目标点集合
};

enum AreaType {
    UNDEFINED_AREA = 1,
    VORONOI_AREA,         // 维诺图区域
    CUSTOM_AREA           // 人工自定义区域
};

struct AreaInfo {
    AreaType area_type = AreaType::UNDEFINED_AREA;  // 区域类型
    CleanModeType clean_type = DRY_SWEEP;           // 区域清扫类型
    std::string hdmap_id;                           // 选定区域所在hdmap中的区域id
    std::string area_id;                            // 区域id号
    Point3D center_pose;                            // 区域中心点
    double center_pose_heading = 0.0;               // 区域中心点主方向
    double area_size = 0.0;                         // 区域面积
    double area_perimeter = 0.0;                    // 区域周长
    std::vector<PublishData::Point3D> area_start_ccover_path;  // 区域全覆盖路径1
    std::vector<PublishData::Point3D> area_end_ccover_path;    // 区域全覆盖路径2
    std::vector<PublishData::Point3D> area_slip_points;        // 区域溜边路径（边界不包含障碍物）
    std::vector<PublishData::Point3D> area_cruise_points;      // 区域巡航路径
    std::vector<LaneWaypoint> area_bound_points;               // 区域边界点集合
};

struct CompleteCoverTask {
    CompleteCoverTaskType task_type;                // 全覆盖任务类型
    CleanModeType clean_type = DRY_SWEEP;           // 全覆盖清扫类型
    bool has_other_complete_region = false;         // 是否有自选区域进行全覆盖任务，false为无
    std::vector<AreaInfo> area_info;                // 自选区域信息
    bool has_return_start_pose = false;             // 是否返回返航点
    std::vector<std::pair<RoutingTaskType,RoutingTaskTarget >> return_waypoints; // 返航信息集合，输入单个或多个返航点信息，内部自行处理
};

enum LocalPlanningTaskType{
    LOCAL_PLANNING_TASK_UNDEFINED = 1,
    TASK_UPDATE_PLAN_STATUS,                        //决策规划更新当前规划状态
    TASK_UPDATE_REQUEST,                            //决策规划请求下一个子任务
    TASK_RECOVERY_PLAN_REQUEST,                     //决策规划填入obstacles\blacklisted_lane\blacklisted_road信息信息后，请求重规划
};

struct LocalPlanningTask {
    LocalPlanningTaskType local_planning_task_type;     // 任务类型
    LocalPlanningTaskStatus local_planning_task_status; // 决策规划规划状态（行驶过程中的规划状态）
    DecisionResult local_planning_decision_result;      // 决策规划决策类型（结构化道路行驶过程中，停车让行、靠边停车、超车、跟车等决策类型）
    uint32_t task_sequence_num;                          // 决策规划当前执行的任务id
    LaneWaypoint current_path_point;                     // 决策规划车辆匹配当前执行任务的轨迹点
    bool has_parking_space = false;                      // 是否有停车位信息，若有则需填写下述信息
    ParkingSpace parking_space_info;                     // 决策规划泊入的车位信息
    ValetParkingStage valet_parking_stage;               // 决策规划泊车状态信息
};

struct CustomTask {
    std::vector<LaneWaypoint> path_points;   // 自定义路径信息
    CleanModeType clean_type = DRY_SWEEP;   // 清扫类型
    SmoothErrorCode status = SMOOTH_OK;      // 反馈平滑自定义路径的状态
};

enum UserInterruptTaskType{
    UNDEFINED_TASK,                          // 未定义
    STOP_TASK,                               // 停止任务
    CONTINUE_TASK,                           // 继续任务
    CANCEL_TASK,                             // 取消任务
};

struct UserInterruptTask{
    UserInterruptTaskType user_interrupt_task_type = UNDEFINED_TASK; // 用户中断任务类型
};

struct Task {
    TaskAttribute  task_attribute;        // 任务信息
    TaskMode task_type;                   // 任务类型信息
    RoutingTask routing_task;             // 全局任务规划信息
    CompleteCoverTask complete_cover_task;// 全覆盖任务信息
    LocalPlanningTask local_planning_task;// 决策规划规划任务信息
    CustomTask custom_task;               // 用户自定义路径任务信息
    UserInterruptTask user_interrupt_task;// 用户中断任务
};

struct VehicleInfo {
    CarType_e vehicle_type;                   // 车辆类型
    VehicleID vehicle_id;                     // 车辆id
    RubbishInfo rubbish_info;                 // 车辆垃圾箱信息
    BatteryInfo battery_info;                 // 车辆电量信息
    WaterInfo water_info;                     // 车辆水量信息
    DeviceStatus device_status ;              // 车辆及当前工作任务状态
};


struct RoutingRequest {
    Header header;                             // 任务标签信息
    std::string task_name;                     // 任务名称
    PointLLH map_origin_point;                 // 地图原点信息
    std::vector<LaneWaypoint> waypoint;        // 无人车起点信息
    std::vector<LaneSegment> blacklisted_lane; // 堵塞车道信息
    std::vector<std::string> blacklisted_road; // 堵塞道路信息
    PredictionObstacles obstacles;             // 外部障碍物信息
    VehicleInfo vehicle_info;                  // 车辆信息
    bool has_task = false;                     // 是否执行任务
    Task task;                                 // 任务信息
    std::string extand_interface;              // 拓展预留接口
};


struct RoutingResponse {
    Header header;                             // 输出任务信息标签
    std::vector<RoadSegment> road;             // 输出结构化环境下，规划信息
    std::vector<LaneWaypoint> waypoints;       // 输出完整路径点集合
    RoutingRequest routing_request;            // 输出输入任务的信息
    RoutingStatus status;                      // 输出状态信息
    std::string task_name;                     // 任务名称
    TaskStatisticsInfo task_record_info;       // 记录统计任务信息
};


} // namespace PublishData

namespace boost {
namespace serialization {
template<class Archive>
void serialize(Archive & ar, PublishData::VehicleInfo &vehicle_info, const unsigned int version) {
    ar & vehicle_info.vehicle_type;
    ar & vehicle_info.vehicle_id;
    ar & vehicle_info.rubbish_info;
    ar & vehicle_info.battery_info;
    ar & vehicle_info.device_status;
}
template<class Archive>
void serialize(Archive & ar, PublishData::RoutingStatus &routing_status, const unsigned int version) {
    ar & routing_status.error_code;
    ar & routing_status.msg;
}



template<class Archive>
void serialize(Archive & ar, PublishData::RoutingTaskTarget &routing_task_target,const unsigned int version) {
    ar & routing_task_target.target_info;
    ar & routing_task_target.parking_space_info;
}
template<class Archive>
void serialize(Archive & ar, std::pair<PublishData::RoutingTaskType,PublishData::RoutingTaskTarget> &info, const unsigned int version) {
    ar & info.first;
    ar & info.second;
}
template<class Archive>
void serialize(Archive & ar, PublishData::RoutingTask &routing_task,const unsigned int version) {
    ar & routing_task.task_type_waypoints;
}

template<class Archive>
void serialize(Archive & ar, PublishData::CompleteCoverTask &cover_task,const unsigned int version) {
    ar & cover_task.task_type;
    ar & cover_task.clean_type;
    ar & cover_task.has_other_complete_region;
    ar & cover_task.area_info;
    ar & cover_task.has_return_start_pose;
    ar & cover_task.return_waypoints;
}



template<class Archive>
void serialize(Archive & ar, PublishData::AreaInfo &area_info,const unsigned int version) {
    ar & area_info.area_type;
    ar & area_info.clean_type;
    ar & area_info.hdmap_id;
    ar & area_info.area_id;
    ar & area_info.center_pose;
    ar & area_info.center_pose_heading;
    ar & area_info.area_size;
    ar & area_info.area_perimeter;
    ar & area_info.area_start_ccover_path;
    ar & area_info.area_end_ccover_path;
    ar & area_info.area_slip_points;
    ar & area_info.area_cruise_points;
    ar & area_info.area_bound_points;
}

template<class Archive>
void serialize(Archive & ar, PublishData::LocalPlanningTask &planning_task,const unsigned int version) {
    ar & planning_task.local_planning_task_type;
    ar & planning_task.local_planning_decision_result;
    ar & planning_task.local_planning_task_status;
    ar & planning_task.task_sequence_num;
    ar & planning_task.current_path_point;
    ar & planning_task.has_parking_space;
    ar & planning_task.parking_space_info;
    ar & planning_task.valet_parking_stage;
}

template<class Archive>
void serialize(Archive & ar, PublishData::CustomTask &custom_task,const unsigned int version) {
    ar & custom_task.path_points;
    ar & custom_task.clean_type;
    ar & custom_task.status;
}

template<class Archive>
void serialize(Archive & ar, PublishData::UserInterruptTask &userInterTask,const unsigned int version) {
    ar & userInterTask.user_interrupt_task_type;
}

template<class Archive>
void serialize(Archive & ar, PublishData::Task &task,const unsigned int version) {
    ar & task.task_attribute;
    ar & task.task_type;
    ar & task.routing_task;
    ar & task.complete_cover_task;
    ar & task.local_planning_task;
    ar & task.custom_task;
    ar & task.user_interrupt_task;
}


template<class Archive>
void serialize(Archive & ar, PublishData::RoutingRequest &request,const unsigned int version) {
    ar & request.header;
    ar & request.task_name;
    ar & request.map_origin_point;
    ar & request.waypoint;
    ar & request.blacklisted_lane;
    ar & request.blacklisted_road;
    ar & request.obstacles;
    ar & request.vehicle_info;
    ar & request.has_task;
    ar & request.task;
    ar & request.extand_interface;
}

template<class Archive>
void serialize(Archive & ar, PublishData::RoutingResponse &routing,const unsigned int version) {
    ar & routing.header;
    ar & routing.road;
    ar & routing.waypoints;
    ar & routing.routing_request;
    ar & routing.status;
    ar & routing.task_name;
    ar & routing.task_record_info;
}

}
}
#endif // ROUTING_PUBLISH_H_
