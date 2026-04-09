#ifndef TASK_STATUS_H_
#define TASK_STATUS_H_

namespace PublishData {

enum DeviceWoringStatus{
    DEVICE_STATUS_UNKNOWN = 0,    // 未定义状态
    DEVICE_OFFLINE = 1,           // 设备离线状态
    DEVCICE_ONLINE = 2,           // 设备在线状态
    DEVICE_EMERGENCY_STOP = 3,    // 设备急停状态
    DEVICE_IDLE = 4,              // 设备空闲状态
    DEVICE_AUTOMATIC_DRIVING = 5, // 设备自动驾驶状态
    DEVICE_MANUAL_DRIVING = 6,    // 设备人工驾驶状态
};

enum CleanExecutionStatus{
     CLEAN_STATUS_UNKNOWN = 0,     // 未定义状态
     CELAN_LOADING_PATH = 1,       // 加载清扫路径
     CELAN_TO_POINT = 2,           // 前往清扫点
     CLEAN_WORKING = 3,            // 清扫工作中
     CLEAN_STOP = 4,               // 清扫暂停 - 人工触发暂停
     CLEAN_COMPLETED = 5,          // 清扫完成
     CLEAN_YIELDING = 6,           // 清扫让行中
     CLEAN_REPLANNING = 7,         // 清扫重规划路线中
     CLEAN_TERMINATION = 8,        // 清扫终止 -人工触发
     CLEAN_IN_FAULT = 9,           // 清扫故障中
     CLEAN_FAILED = 10,            //清扫失败
};

enum NavigationExecutionStatus{
     NAV_STATUS_UNKNOWN = 0,      // 未定义状态
     NAV_LOADING_PATH = 1,        // 加载导航（召回）路径
     NAV_EXECUTING = 2,           // 导航（召回）执行中
     NAV_STOP = 3,                // 导航（召回）暂停- 人工触发暂停
     NAV_COMPLETED = 4,           // 导航（召回）完成
     NAV_YIELDING =  5,           // 导航（召回）让行中
     NAV_REPLANNING = 6,          // 导航（召回）重规划路线中
     NAV_TERMINATION = 7,         // 导航（召回）终止-人工触发
     NAV_IN_FAULT = 8,            // 导航（召回）故障中
     NAV_FAILED = 9,              // 导航（召回）失败
};

enum ParkingExecutionStatus{
     PARKING_STATUS_UNKNOWN = 0,        //未定义状态
     PARKING_TO_STATION = 1,           //前往泊车位
     PARKING_IN_EXECUTING = 2,        //泊车入库进行中
     PARKING_IN_SUCCESS = 3,         //泊车入库成功
     PARKING_IN_FAILED = 4,         //泊车入库失败
     PARKING_OUT_EXECUTING = 5,    //出库进行中
     PARKING_OUT_SUCCESS = 6,     //出库成功
     PARKING_OUT_FAILED = 7,      //出库失败
};

enum ParkigType{
    UNKNOWN_TYPE = 0,             // 未定义类型
    PARKING = 1,                  // 正常泊车
    CHARGE = 2,                   // 充电类型
    GARBAGE = 3,                  // 垃圾触发类型
    WATER = 4,                    // 水箱触发类型
};

enum AfterParkingExecutionStatus{
     AFTER_PARKING_STATUS_UNKNOWN = 0,  // 未定义状态
     AFTER_PARKING_WAITING = 1,         // 任务等待中
     AFTER_PARKING_EXECUTING = 2,       // 任务进行中
     AFTER_PARKING_FINISH = 3,          // 任务完成
     AFTER_PARKING_IN_FAULT = 4,        // 任务故障中
     AFTER_PARKING_FAILED = 5,          // 任务失败
};

struct CleanTaskStatus{
    bool has_nav_task = false;                                      // 清扫任务中是否有导航任务
    NavigationExecutionStatus nav_status = NAV_STATUS_UNKNOWN;      // 清扫任务中导航任务的状态
    CleanExecutionStatus clean_status = CLEAN_STATUS_UNKNOWN;       // 清扫任务中清扫任务的状态
    bool has_parking_task = false;                                  // 清扫任务中是否有泊车出入库任务
    ParkigType parking_type = UNKNOWN_TYPE;                              // 清扫任务完成后的泊车类型
    ParkingExecutionStatus parking_status = PARKING_STATUS_UNKNOWN; // 清扫任务中泊车出入库状态
    AfterParkingExecutionStatus after_parking_status = AFTER_PARKING_STATUS_UNKNOWN; //泊车完成后的任务状态
};

struct NavigationTaskStatus{
    bool has_nav_task = false;                                      // 导航任务中是否有导航任务
    NavigationExecutionStatus nav_status = NAV_STATUS_UNKNOWN;      // 导航任务中导航任务的状态
    bool has_parking_task = false;                                  // 导航任务中是否有泊车出入库任务
    ParkigType parking_type = UNKNOWN_TYPE;                         // 导航任务完成后的泊车类型
    ParkingExecutionStatus parking_status = PARKING_STATUS_UNKNOWN; // 导航任务中泊车出入库任务
    AfterParkingExecutionStatus after_parking_status = AFTER_PARKING_STATUS_UNKNOWN; //泊车完成后的任务状态
};

struct InterruptTaskStatus{
    ParkigType interrupt_type = UNKNOWN_TYPE;                                   //中断任务类型
    bool has_nav_task = false;                                                // 中断任务中是否有导航任务
    NavigationExecutionStatus nav_status = NAV_STATUS_UNKNOWN;                // 中断任务中导航任务的状态
    bool has_parking_task = false;                                        // 中断任务中是否有泊车出入库任务
    ParkingExecutionStatus parking_status = PARKING_STATUS_UNKNOWN;       // 中断任务中泊车出入库状态信息
    AfterParkingExecutionStatus after_parking_status = AFTER_PARKING_STATUS_UNKNOWN;//泊车完成后的任务状态
};

struct DeviceStatus{
    DeviceWoringStatus device_history_status = DEVICE_STATUS_UNKNOWN;     // 设备历史状态
    DeviceWoringStatus device_current_status = DEVICE_STATUS_UNKNOWN;     // 设备当前状态
    bool is_clean_task = false;                                           // 当前是否处于清扫任务， true为处于
    CleanTaskStatus clean_task_status;                                    // 设备清扫任务状态
    bool is_nav_task = false;                                             // 当前是否处于导航任务， true为处于
    NavigationTaskStatus nav_task_status;                                 // 设备导航任务状态
    bool is_interrupt_task = false;                                       // 当前是否处于中断任务， true为处于
    InterruptTaskStatus interrupt_task_status;                            // 设备中断任务状态
};

}

namespace boost {
namespace serialization {
template<class Archive>
void serialize(Archive & ar, PublishData::CleanTaskStatus &clean_task_status, const unsigned int version) {
    ar & clean_task_status.has_nav_task;
    ar & clean_task_status.nav_status;
    ar & clean_task_status.clean_status;
    ar & clean_task_status.has_parking_task;
    ar & clean_task_status.parking_type;
    ar & clean_task_status.parking_status;
    ar & clean_task_status.after_parking_status;
}

template<class Archive>
void serialize(Archive & ar, PublishData::NavigationTaskStatus &navigation_task_status,const unsigned int version) {
    ar & navigation_task_status.has_nav_task;
    ar & navigation_task_status.nav_status;
    ar & navigation_task_status.has_parking_task;
    ar & navigation_task_status.parking_type;
    ar & navigation_task_status.parking_status;
    ar & navigation_task_status.after_parking_status;
}

template<class Archive>
void serialize(Archive & ar, PublishData::InterruptTaskStatus &interrupt_task_status,const unsigned int version) {
    ar & interrupt_task_status.interrupt_type;
    ar & interrupt_task_status.has_parking_task;
    ar & interrupt_task_status.parking_status;
    ar & interrupt_task_status.after_parking_status;
}

template<class Archive>
void serialize(Archive & ar, PublishData::DeviceStatus &DeviceStatus,const unsigned int version) {
    ar & DeviceStatus.device_history_status;
    ar & DeviceStatus.device_current_status;
    ar & DeviceStatus.is_clean_task;
    ar & DeviceStatus.clean_task_status;
    ar & DeviceStatus.is_nav_task;
    ar & DeviceStatus.nav_task_status;
    ar & DeviceStatus.is_interrupt_task;
    ar & DeviceStatus.interrupt_task_status;
}
}
}
#endif //TASK_STATUS_H_
