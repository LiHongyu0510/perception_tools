#ifndef SOFTWARE_PUBLISH_H
#define SOFTWARE_PUBLISH_H

#include "CommonPublish.h"
#include "planning_publish/PlanningPublish.h"
#include "MSFLPublish.h"
#include <cstdint>
#include <map>

using namespace std;
using namespace PublishData;

namespace PublishData {

   enum LiDARLOC
    {
        LiDAR_TOPRIGHT = 0,
        LiDAR_TOPLEFT,
        LiDAR_BOTTOMRIGHT,
        LiDAR_BOTTOMLEFT,
        LiDAR_CENTER,
        LiDAR_BLIND_FRONT,
        LiDAR_BLIND_BACK,
        LiDAR_DABAI_INDEX_0,
        LiDAR_DABAI_INDEX_1,
        LiDAR_DABAI_INDEX_2,
        LiDAR_DABAI_INDEX_3
    };
    
    enum CAMERALOC
    {
        CAMERA_INDEX_0 = 0,
        CAMERA_INDEX_1,
        CAMERA_INDEX_2,
        CAMERA_INDEX_3,
        CAMERA_INDEX_4,
        CAMERA_INDEX_5,
        CAMERA_INDEX_6,
        CAMERA_INDEX_7
    };

    enum BAFFLEPLATE
    {
        BAFFLEPLATE_DOWN = 0,   //吸风挡板放下
        BAFFLEPLATE_UP          //吸风挡板提起
    };

    enum MOTIONCTRL
    {
        MOTIONCTRL_NORMAL = 0,  //正常行驶
        MOTIONCTRL_PAUSE        //暂停行驶
    };

    enum SPEED_GRAR
    {
        SPEED_GRAR_LOW = 0,
        SPEED_GRAR_MIDDLE,
        SPEED_GRAR_HIGH
    };

    struct SoftCommand {
        uint64_t timestamp_ms;
        bool auto_charging = false;
        bool auto_dumping = false;
        bool water_adding = false;
        bool valet_parking = false;
        bool on_side_stop = false;
        bool return_to_lane = false;

        int defalut_0;
        int defalut_1;
    };

    struct HMIToControlMsg {
        int DriveMode_flag; // 0：手动模式；1：自动驾驶模式；其它为预留
        int SysStatus_flag; // 1：表示自动驾驶系统正常；其它为预留
        short SpeedGear;    //车速挡位
        short FanFreq;      //风机频率挡位
        short BrushSpeed;   //扫刷转速挡位
        short SpraySwitch;  //喷水开关
        short BafflePlate;  //吸风挡板: 0:放下(关闭),  1:抬起
        short MotionCtrl;   //运动控制: 0:正常行驶,  1:暂停行驶
    };

    struct SwitchHDMapInfo
    {
        long    drivemode;      //  0:stop auto drive   1:continue auto drive
        std::string  sceneName;  // Scene name, such as "1_scene"
        std::string  hdmapName;  // HD Map name, such as "1_hdmap"
    };

    enum PncStatusCode
    {
        FINAL_OK,	    //PNC正常
        MAP_LOAD_ERROR, 	//地图文件加载错误
        CONFIG_LOAD_ERROR,	//配置文件加载错误
        LOCATION_LLH_OUT_OF_RANGE,	    //定位距离超出范围（此项表示找不到地图）
        LOCATION_MSFL_ERROR, //定位信号异常
        LOCATION_SELECTED_DESTINATION_INPROPER, //目的地点选取异常
        PROJECTION_DISTANCE_OUT_OF_RANGE, //投影距离超出范围（此项也表示找不到地图）
        PROJECTION_ANGLE_OUT_OF_RANGE,	//自车航向角超过范围
        LANE_LEFT_WIDTHS_OUT_OF_RANGE,	//左边界超出范围
        LANE_RIGHT_WIDTHS_OUT_OF_RANGE,	//右边界超出范围
        LANE_LEFT_WIDTHS_MATCH_ERROR,  //左边界匹配异常
        LANE_RIGHT_WIDTHS_MATCH_ERROR, //右边界匹配异常
        ROAD_WIDTHS_OUT_OF_RANGE,   	//道路宽度超出范围
        LANE_CENTER_POINTS_ERROR,	    //中心点异常
        LANE_STATION_ERROR,         	//站点异常
        LANE_TERMINAL_ERROR,        	//终点异常
        LANE_SITE_ERROR,	            //Site异常
        SWITCH_ERROR,	                //地图切换异常
        UNKNOW_ERROR
    };

    struct PncStatus
    {
        PncStatusCode code;
    };

    // 高精地图信息
    struct HdMapInfo
    {
        uint32_t hdmap_id;
        std::string hdmap_name;
        std::string path;
        std::string dsc; 
    };

    //地图场景信息
    struct SceneInfo
    {
        uint32_t scene_id;
        std::string scene_name;
        std::map<int /*hdmap_id*/, HdMapInfo> mapInfos;
    };

    //区域信息
    struct ZoneInfo
    {
        uint32_t zone_id;
        std::string zone_name;
        std::map<int /*scene_id*/, SceneInfo> sceneInfos;
    };

    // 低电回充设置
    struct PowerChargeSetting
    {
        double  low_power_threshold = 0.2;     //低电触发回充阈值
        bool    charge_on_idle = true;          //空闲时是否启动低电回充
        bool    auto_charging = false;           //是否自动充电
        double  smart_power_remain_percentage_task = 0.5;    //智能充电设置剩余可执行清扫任务的电量百分数
        double  smart_power_threshold = 0.2;    //智能充电剩余电量阈值
    };

    // 低水位设置
    struct WaterAddSetting
    {
        bool    enable_water_adding = true;     //是否启用低水位触发断点回加水站补水功能
        double  low_water_threshold = 0.2;     //低水位触发回加水站阈值
        bool    auto_adding = false;             //是否自动加水
    };

    //垃圾
    struct GarbageDumpSetting
    {
        double  free_space_garbage_threshold = 0.2;   //垃圾箱剩余空间触发回垃圾站阈值
        bool    auto_dumping = false;                 //是否自动倒垃圾
    };

    // 用户设置
    struct UserSettings
    {
        PowerChargeSetting power_setting;
        GarbageDumpSetting garbage_setting;
        WaterAddSetting water_setting;

        CleanModeType clean_mode = UNDEFINED_CLEAN_MODE;    // 用户设置的清扫类型
        uint32_t holdback_duration_threshold;   //长时间阻挡车辆运行后通知用户的阈值,单位:秒
    };

    // 传感器失效设置
    struct SensorBreakdownSettings
    {
        uint32_t lidar_breakdown;               //激光雷达失效设置,某个雷达失效后将按bit位置1, bit从低到高依次对应LiDARLOC的ID顺序
        uint32_t camera_breakdown;              //摄像头失效设置,某个摄像头失效后将按bit位置1, bit从低到高依次对应CAMERALOC的ID顺序
        uint32_t untrasonic_radar_breakdown;    //超声波雷达失效设置,某个探头失效后将按bit位置1, bit从低到高依次对应超声波雷达的ID顺序
        uint32_t millwave_radar_breakdown;      //毫米波波雷达失效设置,某个雷达失效后将按bit位置1, bit从低到高依次对应毫米波雷达的ID顺序
        uint32_t wheel_speed_breakdown;         //轮速仪失效设置,某个轮速仪失效后将按bit位置1, bit从低到高依次对轮速仪的ID顺序
        uint32_t water_level_breakdown;         //水箱水位传感器失效设置, 0:正常, 1:失效
        uint32_t garbage_level_breakdown;       //垃圾箱容量传感器失效设置, 0:正常, 1:失效
    };

    enum SERVER_CONNECT_TYPE
    {
        ONLINE, 	 //在线版
        STANDALONE	 //单机版
    };

    enum LOCATION_SOURCE_TYPE
    {
        LOCATION_GNSS,          //卫星定位
        LOCATION_BASE_STATION   //基站定位
    };

    struct VehicleInformation
    {
        SERVER_CONNECT_TYPE server_connect;     //车辆和后台服务器连接方式
        LOCATION_SOURCE_TYPE location_source;   //车辆定位数据源
    };

}

namespace boost {
    namespace serialization {
        template<class Archive>
        void serialize(Archive & ar,
        PublishData::SoftCommand & soft_command,
        const unsigned int version) {
            ar & soft_command.timestamp_ms;
            ar & soft_command.auto_charging;
            ar & soft_command.auto_dumping;
            ar & soft_command.water_adding;
            ar & soft_command.valet_parking;
            ar & soft_command.on_side_stop;
            ar & soft_command.return_to_lane;
            ar & soft_command.defalut_0;
            ar & soft_command.defalut_1;
        }

        template <class Archive>
        void serialize(Archive &ar, PublishData::HMIToControlMsg &HMImsg, const unsigned int version) {
            ar &HMImsg.DriveMode_flag;
            ar &HMImsg.SysStatus_flag;
            ar &HMImsg.SpeedGear;
            ar &HMImsg.FanFreq;
            ar &HMImsg.BrushSpeed;
            ar &HMImsg.SpraySwitch;
            ar &HMImsg.BafflePlate;
            ar &HMImsg.MotionCtrl;
        }

        template <class Archive>
        void serialize(Archive &ar, PublishData::PowerChargeSetting &setting, const unsigned int version) {
            ar &setting.low_power_threshold;
            ar &setting.charge_on_idle;
            ar &setting.auto_charging;
            ar &setting.smart_power_remain_percentage_task;
            ar &setting.smart_power_threshold;
        }

        template <class Archive>
        void serialize(Archive &ar, PublishData::WaterAddSetting &setting, const unsigned int version) {
            ar &setting.enable_water_adding;
            ar &setting.low_water_threshold;
            ar &setting.auto_adding;
        }

        template <class Archive>
        void serialize(Archive &ar, PublishData::GarbageDumpSetting &setting, const unsigned int version) {
            ar &setting.free_space_garbage_threshold;
            ar &setting.auto_dumping;
        }

        template <class Archive>
        void serialize(Archive &ar, PublishData::UserSettings &settings, const unsigned int version) {
            ar &settings.power_setting;
            ar &settings.garbage_setting;
            ar &settings.water_setting;
            ar &settings.holdback_duration_threshold;
        }  

        template <class Archive>
        void serialize(Archive &ar, PublishData::SensorBreakdownSettings &settings, const unsigned int version) {
            ar &settings.lidar_breakdown;
            ar &settings.camera_breakdown;
            ar &settings.untrasonic_radar_breakdown;
            ar &settings.millwave_radar_breakdown;
            ar &settings.wheel_speed_breakdown;
            ar &settings.water_level_breakdown;
            ar &settings.garbage_level_breakdown;
        }

        template <class Archive>
        void serialize(Archive &ar, PublishData::VehicleInformation &info, const unsigned int version) {
            ar &info.server_connect;
            ar &info.location_source;
        }                                       
    }
}
#endif
