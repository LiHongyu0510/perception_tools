#ifndef TASK_STATISTICS_H_
#define TASK_STATISTICS_H_

#include <vector>
#include <string>
#include <set>
#include "RoutingCommon.h"
#include "TaskStatus.h"

namespace PublishData {

struct PowerStatisticsInfo{
    double initial_power = 0.0;                  // 初始电量
    double current_power = 0.0;                  // 当前电量
};

struct WaterStatisticsInfo{
    double initial_water = 0.0;                  // 初始水箱水量
    double current_water = 0.0;                  // 当前水箱水量
};

struct GarbageStatisticsInfo{
    double initial_garbage = 0.0;                // 初始垃圾箱容量
    double current_garbage = 0.0;                // 当前垃圾箱容量
};

struct CleanTaskStatisticsInfo{
    TaskMode task_type = TASK_MODE_UNDEFINED;    // 清扫任务类型
    CompleteCoverTaskType ccover_task_type;      // 全覆盖任务类型
    CleanModeType clean_type;                    // 清扫方式类型
    TaskTime clean_task_time;            // 清扫预约时间
    PowerStatisticsInfo power_statistics_info;   // 清扫电量信息
    WaterStatisticsInfo water_statistics_info;   // 清扫水量信息
    GarbageStatisticsInfo garbage_statistics_info;// 清扫垃圾箱信息
    double estimate_time = 0.0;                  // 预估清扫时间，单位小时
    double real_time = 0.0;                      // 当前真实运行已清扫时间，单位小时
    double estimate_power = 0.0;                 // 预估清扫消耗电量，单位百分比0-1
    double real_power = 0.0;                     // 当前真实运行已消耗电量，单位百分比0-1
    double estimate_water = 0.0;                 // 预估清扫消耗水量，单位百分比0-1
    double real_water = 0.0;                     // 当前真实运行已消耗水量，单位百分比0-1
    double estimate_garbage = 0.0;               // 预估清理垃圾量，单位kg
    double real_garbage = 0.0;                   // 真实清理垃圾量，单位kg
    std::vector<LaneWaypoint> history_waypoints;       //已清扫的历史轨迹点
    double clean_area = 0.0;                           //实时清扫面积
    double total_clean_area = 0.0;                     //总清扫面积
    double clean_task_completion_percentage = 0.0;     // 清扫任务完成百分比
};


struct NavigationTaskStatisticsInfo{
    TaskMode task_type = TASK_MODE_UNDEFINED;          // 导航任务类型
    TaskTime navigation_task_time;                     // 导航任务时间
    PowerStatisticsInfo power_statistics_info;         // 电量信息
    double estimate_time = 0.0;                        // 预估完成时间
    double real_time = 0.0;                            // 实际使用时间
    double estimate_power = 0.0;                       // 预估完成消耗电量
    double real_power = 0.0;                           // 实际消耗电量
    double navigation_task_completion_percentage = 0.0; // 导航任务完成率
    bool has_parking_task = false;                      //是否有泊车任务
    TaskTime task_time;                                // 充电/到垃圾/加水任务起始时间
    double   consumed_time = 0.0;                      //充电/到垃圾/加水任务消耗时间
};

struct InterruptTaskStatisticsInfo{
     int power_interrupt_task_num = 0;                 // 电量中断任务次数
     int garbage_interrupt_task_num = 0;               // 垃圾箱中断任务次数
     int water_interrupt_task_num = 0;                 // 水箱中断任务次数
     int user_interrupt_task_num = 0;                  // 用户中断任务次数
     std::vector<NavigationTaskStatisticsInfo> power_interrupt_task_statistics;   //电量不足中断任务信息
     std::vector<NavigationTaskStatisticsInfo> garbage_interrupt_task_statistics; // 垃圾箱满中断任务信息
     std::vector<NavigationTaskStatisticsInfo> water_interrupt_task_statistics;   // 水箱水不足中断任务信息
     std::vector<NavigationTaskStatisticsInfo> user_interrupt_task_statistics;    // 用户中断任务信息
};

enum RecoveryTaskType{
    UNKOWN_RECOVERY_TYPE = 0,              // 未定义
    CLEAN_RECOVERY_PLAN_TASK,              // 清扫重规划任务
    NAV_RECOVERY_PLAN_TASK,                // 导航重规划任务
    POWER_INTERRUPT_RECOVERY_PLAN_TASK,    // 电量中断重规划任务
    WARTE_INTERRUPT_RECOVERY_PLAN_TASK,    // 水箱中断重规划任务
    GARBAGE_INTERRUPT_RECOVERY_PLAN_TASK,  // 垃圾中断重规划任务
    USER_INTERRUPT_RECOVERY_PLAN_TASK,     // 用户中断重规划任务
 };
enum RecoveryPlanningType{
    UNDEFINED_RECOVERY_PLANNING_TYPE = 0,   // 未定义
    CCOVERING_RECOVERY_PLAN,                // 全覆盖重规划
    USER_CUSTOM_CCOVERING_RECOVERY_PLAN,    // 用户自定义全覆盖重规划
    TARGET_RECOVERY_PLAN,                   // 目标点重规划
    BREAKPOINT_RECOVERY_PLAN,               // 挣脱点重规划
};
struct RecoveryTaskInfo{
     int recovery_task_num = 0;
     RecoveryTaskType cur_recovery_task_type = UNKOWN_RECOVERY_TYPE;       //  当前重规划任务类型:  清扫重规划任务，导航重规划任务，中断重规划任务
     RecoveryPlanningType cur_recovery_planning_type = UNDEFINED_RECOVERY_PLANNING_TYPE; // 当前重规划方式：全覆盖重规划、 用户自定义全覆盖重规划、目标点重规划、挣脱点重规划
     std::vector<TaskMode> recovery_task_vec;                              //  所有基于基础任务进行重规划的任务信息
     std::vector<LaneWaypoint> recovery_start_waypoints;                   //  所有重规划起点信息
     std::vector<std::vector<LaneSegment>> recovery_blacklisted_lane_vec;  //  所有重规划堵塞车道信息
     std::vector<std::vector<std::string>> recovery_blacklisted_road_vec;  //  所有重规划堵塞道路信息
     std::vector<PredictionObstacles> recovery_obstacles_vec;              //  所有重规划外部障碍物信息
     std::vector<std::vector<LaneWaypoint>> history_waypoints;             //  所有重规划前的任务路径
     std::vector<std::vector<LaneWaypoint>> recovery_waypoints;            //  所有重规划后的任务路径
};

//分段子任务
struct TaskPathInfo {
     Header task_header;                           // 子任务header信息，包含任务id
     TaskMode task_type;                           // 子任务类型
     bool is_fixed_task = false;                   // 子任务是否为固定任务，true为固定子任务，有路径信息，false为随机性任务，需上一个子任务完成后才可以更新
     std::vector<LaneWaypoint> task_path_waypoints;// 子任务路径
};

//任务统计信息
struct TaskStatisticsInfo{
   TaskMode initial_task_type = TASK_MODE_UNDEFINED;              //初始任务类型
   TaskMode current_task_type = TASK_MODE_UNDEFINED;             //当前任务类型
   DeviceStatus  device_status;                                  //设备状态
   CleanTaskStatisticsInfo  clean_task_statisticis_info;          // 清扫任务信息记录
   NavigationTaskStatisticsInfo navigation_task_statisticis_info; // 导航任务信息记录
   InterruptTaskStatisticsInfo interrupt_task_statisticis_info;   // 中断任务信息记录
   RecoveryTaskInfo recover_task_info;                            // 重规划任务信息记录
   bool is_update_task_paths = false;                             // 是否更新任务路径
   std::vector<TaskPathInfo> task_paths_info;                     // 完整任务路径信息记录(以子任务分段形式组装)
};
}


namespace boost {
namespace serialization {
template<class Archive>
void serialize(Archive & ar, PublishData::PowerStatisticsInfo &power_statistics_Info, const unsigned int version) {
    ar & power_statistics_Info.initial_power;
    ar & power_statistics_Info.current_power;
}

template<class Archive>
void serialize(Archive & ar, PublishData::WaterStatisticsInfo &water_statistics_info,const unsigned int version) {
    ar & water_statistics_info.initial_water;
    ar & water_statistics_info.current_water;
}

template<class Archive>
void serialize(Archive & ar, PublishData::GarbageStatisticsInfo &garbage_statistics_info,const unsigned int version) {
    ar & garbage_statistics_info.initial_garbage;
    ar & garbage_statistics_info.current_garbage;
}

template<class Archive>
void serialize(Archive & ar, PublishData::CleanTaskStatisticsInfo &clean_task_statistics_info,const unsigned int version) {
    ar & clean_task_statistics_info.task_type;
    ar & clean_task_statistics_info.clean_task_time;
    ar & clean_task_statistics_info.power_statistics_info;
    ar & clean_task_statistics_info.water_statistics_info;
    ar & clean_task_statistics_info.garbage_statistics_info;
    ar & clean_task_statistics_info.estimate_time;
    ar & clean_task_statistics_info.real_time;
    ar & clean_task_statistics_info.estimate_power;
    ar & clean_task_statistics_info.real_power;
    ar & clean_task_statistics_info.estimate_water;
    ar & clean_task_statistics_info.real_water;
    ar & clean_task_statistics_info.estimate_garbage;
    ar & clean_task_statistics_info.real_garbage;
    ar & clean_task_statistics_info.history_waypoints;
    ar & clean_task_statistics_info.clean_area;
    ar & clean_task_statistics_info.total_clean_area;
    ar & clean_task_statistics_info.clean_task_completion_percentage;

}
template<class Archive>
void serialize(Archive & ar, PublishData::NavigationTaskStatisticsInfo &navigation_task_statistics_info, const unsigned int version) {
    ar & navigation_task_statistics_info.task_type;
    ar & navigation_task_statistics_info.navigation_task_time;
    ar & navigation_task_statistics_info.power_statistics_info;
    ar & navigation_task_statistics_info.estimate_time;
    ar & navigation_task_statistics_info.real_time;
    ar & navigation_task_statistics_info.estimate_power;
    ar & navigation_task_statistics_info.real_power;
    ar & navigation_task_statistics_info.navigation_task_completion_percentage;
    ar & navigation_task_statistics_info.has_parking_task;
    ar & navigation_task_statistics_info.task_time;
    ar & navigation_task_statistics_info.consumed_time;
}

template<class Archive>
void serialize(Archive & ar, PublishData::InterruptTaskStatisticsInfo &interrupt_task_statistics_info,const unsigned int version) {
    ar & interrupt_task_statistics_info.power_interrupt_task_num;
    ar & interrupt_task_statistics_info.garbage_interrupt_task_num;
    ar & interrupt_task_statistics_info.water_interrupt_task_num;
    ar & interrupt_task_statistics_info.user_interrupt_task_num;
    ar & interrupt_task_statistics_info.power_interrupt_task_statistics;
    ar & interrupt_task_statistics_info.garbage_interrupt_task_statistics;
    ar & interrupt_task_statistics_info.water_interrupt_task_statistics;
    ar & interrupt_task_statistics_info.user_interrupt_task_statistics;

}
template<class Archive>
void serialize(Archive & ar, PublishData::RecoveryTaskInfo &recovery_info,const unsigned int version) {
    ar & recovery_info.recovery_task_num;
    ar & recovery_info.recovery_task_vec;
    ar & recovery_info.recovery_start_waypoints;
    ar & recovery_info.recovery_blacklisted_lane_vec;
    ar & recovery_info.recovery_blacklisted_road_vec;
    ar & recovery_info.recovery_obstacles_vec;
    ar & recovery_info.history_waypoints;
    ar & recovery_info.recovery_waypoints;
    ar & recovery_info.cur_recovery_task_type;
    ar & recovery_info.cur_recovery_planning_type;
}
template<class Archive>
void serialize(Archive & ar, PublishData::TaskStatisticsInfo &task_statistics_info,const unsigned int version) {
    ar & task_statistics_info.initial_task_type;
    ar & task_statistics_info.current_task_type;
    ar & task_statistics_info.device_status;
    ar & task_statistics_info.clean_task_statisticis_info;
    ar & task_statistics_info.navigation_task_statisticis_info;
    ar & task_statistics_info.interrupt_task_statisticis_info;
    ar & task_statistics_info.recover_task_info;
    ar & task_statistics_info.task_paths_info;
}
template<class Archive>
void serialize(Archive & ar, PublishData::TaskPathInfo &task_path_info,const unsigned int version) {
    ar & task_path_info.task_header;
    ar & task_path_info.task_type;
    ar & task_path_info.is_fixed_task;
    ar & task_path_info.task_path_waypoints;
}
}
}
#endif //TASK_STATISTICS_H_
