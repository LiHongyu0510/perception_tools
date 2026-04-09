#ifndef ROUTING_COMMON_H_
#define ROUTING_COMMON_H_

#include <vector>
#include <string>
#include <set>
#include "../CommonPublish.h"
#include "../hdmap_publish/HdMapPublish.h"
#include "../ChassisPublish.h"
#include "../PredictionObstacle.h"
#include "../MSFLPublish.h"
#include "../planning_publish/PlanningDecision.h"

namespace PublishData {

enum TaskMode{
    TASK_MODE_UNDEFINED = 1, // 未定义任务模式
    ROUTING_MODE,            // 巡航模式
    ROUTING_INTERRUPT_MODE,  // 巡航中断模式
    COMPLETE_COVER_MODE,     // 全覆盖模式
    LOCAL_PLANNING_TRIGGER_MODE, //决策规划触发模式
    CUSTOM_TASK_MODE,        // 用户自定义任务模式
    LOW_CHARGE_MODE,         // 低电量模式（内部触发）
    GARBAGE_TRIGGER_MODE,    // 倒垃圾模式
    WATER_TRIGGER_MODE,      // 加水模式
    BREAK_POINT_CLEAN_MODE,  // 断点续扫模式
    USER_INTERRUPT_MODE,      //用户中断模式
};

enum CompleteCoverTaskType {
    COMPLETE_COVER_TASK_UNDEFINED = 1,
    TASK_COMPLETE_COVER,  //全覆盖清扫任务
    TASK_KEEP_THE_EDGE,   //贴边清扫任务
    TASK_CRUISE_CLEAN     //巡航清扫任务
};
enum NavigationModeType{
     UNDEFINED_NAV_MODE = 1,
     STRUCTION_NAV_MODE,           // 结构化场景规划模式
     UNSTRUCTION_NAV_MODE,         // 非结构化场景规划模式
     PARKING_NAV_MODE              // 停车场场景规划模式
};

enum CleanModeType{
    UNDEFINED_CLEAN_MODE = 1,   //不扫
    DRY_SWEEP,                 //干扫(默认)
    WET_SWEEP,                 //湿扫
};

struct LaneWaypoint {
    std::string id;                // 路径点id: 0 - n
    double s = 0.0;                // 路径点累加距离值
    double heading = 0.0;          // 路径点朝向
    NavigationModeType navigation_mode = UNDEFINED_NAV_MODE;  // 路径点所处规划场景
    CleanModeType clean_mode = UNDEFINED_CLEAN_MODE;          // 路径点所对应的清扫类型
    Point3D pose_xyz; // map coordinate                       // 路径点坐标信息
};

struct LaneSegment {
    std::string id;               // 车道id
    double start_s = 0.0;         // 车道开始s值
    double end_s = 0.0;           // 车道结束s值
};

struct TaskTime {
    std::set<int> years_set;  //任务时间，年，如2022，2023等，不填则默认包含所有年份
    std::set<int> months_set; //任务时间，月，如1，2，...,11,12，最大12数值，不填则默认包含所有月份
    std::set<int> days_set;   //任务时间，日，如1，2，...,30,31，最大31数值，不填则默认包含所有日
    std::set<int> weeks_set;  //任务时间，周，如1，2，...,7,最大7数值，预约循环周几，不填默认无
    std::string day_start_time;        //开始的任务时间，时分秒（xx/xx/xx），斜号分割：0-24小时/0-60分钟/0-60秒
    std::string day_end_time;          //结束的任务时间，时分秒（xx/xx/xx），斜号分割：0-24小时/0-60分钟/0-60秒
};

struct TaskAttribute{
   std::string task_name;                // 任务名称
   TaskTime  schedule_task_time;        // 任务时间
   int task_rounds = 1;                 //任务循环执行次数
   std::string task_period;            //任务时间间隔
};

enum ChangeLaneType {
    FORWARD = 0,                              // 车道属性，直行
    LEFT = 1,                                 // 车道属性，左转
    RIGHT = 2                                 // 车道属性，右转
};

struct Passage {
    std::vector<LaneSegment> segment;        // 车道信息
    bool can_exit = false;                   // 是否可变道
    ChangeLaneType change_lane_type = ChangeLaneType::FORWARD; // 车道属性
};

struct RoadSegment {
    std::string id;                            // 道路id
    std::vector<Passage> passage;              // 道路中车道片段集合
};

} // namespace PublishData

namespace boost {
namespace serialization {


template<class Archive>
void serialize(Archive & ar, PublishData::LaneWaypoint &way_point,const unsigned int version) {
    ar & way_point.id;
    ar & way_point.s;
    ar & way_point.heading;
    ar & way_point.navigation_mode;
    ar & way_point.clean_mode;
    ar & way_point.pose_xyz;
}

template<class Archive>
void serialize(Archive & ar, PublishData::LaneSegment &segment,const unsigned int version) {
    ar & segment.id;
    ar & segment.start_s;
    ar & segment.end_s;
}

template<class Archive>
void serialize(Archive & ar, PublishData::TaskTime &schedule_task_time,const unsigned int version) {
    ar & schedule_task_time.years_set;
    ar & schedule_task_time.months_set;
    ar & schedule_task_time.days_set;
    ar & schedule_task_time.weeks_set;
    ar & schedule_task_time.day_start_time;
    ar & schedule_task_time.day_end_time;
}

template<class Archive>
void serialize(Archive & ar, PublishData::TaskAttribute &task_attribute,const unsigned int version) {
    ar & task_attribute.task_name;
    ar & task_attribute.schedule_task_time;
    ar & task_attribute.task_rounds;
    ar & task_attribute.task_period;
}

template<class Archive>
void serialize(Archive & ar, PublishData::Passage &passage,const unsigned int version) {
    ar & passage.segment;
    ar & passage.can_exit;
    ar & passage.change_lane_type;
}

template<class Archive>
void serialize(Archive & ar, PublishData::RoadSegment &road,const unsigned int version) {
    ar & road.id;
    ar & road.passage;
}

}
}
#endif // ROUTING_PUBLISH_H_
