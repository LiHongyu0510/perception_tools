#ifndef HDMAP_PUBLISH_H_
#define HDMAP_PUBLISH_H_
 
#include <string>
#include <vector>
 
#include "../CommonPublish.h"
#include "MapClearArea.h"
#include "MapCrossWalk.h"
#include "MapJunction.h"
#include "MapLane.h"
#include "MapOverlap.h"
#include "MapSignal.h"
#include "MapSpeedBump.h"
#include "MapStopSign.h"
#include "MapYieldSign.h"
#include "MapRoad.h"
#include "MapParkingSpace.h"
#include "MapPncJunction.h"
#include "MapRsu.h"
#include "MapOpenSpace.h"
#include "MapSafetyisland.h"
#include "MapStopLine.h"
 
namespace PublishData {
 
// 定义如何将地球椭球面投影到平面的结构体
struct Projection {
  // PROJ.4 设置字符串
  std::string proj;
};
 
// 高精地图头部信息结构体
struct HdmapHeader {
  std::string version; // 版本号
  std::string date; // 生成日期
  std::string district; // 所属区域
  std::string generation; // 生成方法
  std::string rev_major; // 主版本修订号
  std::string rev_minor; // 次版本修订号
  std::string vendor; // 供应商
  Projection projection; // 投影信息
  double left = 0.0; // 左边界
  double top = 0.0; // 上边界
  double right = 0.0; // 右边界
  double bottom = 0.0; // 下边界
};
 
// 高精地图整体结构体
struct Map {
  HdmapHeader header; // 地图头部信息
  PointLLH map_origin_point; // 地图原点经纬高信息
  std::vector<Crosswalk> crosswalk; // 人行横道列表
  std::vector<Junction> junction; // 交叉路口列表
  std::vector<Lane> lane; // 车道列表
  std::vector<StopSign> stop_sign; // 停车标志列表
  std::vector<StopLine> stop_line; // 停车线列表
  std::vector<Signal> signal; // 信号灯列表
  std::vector<YieldSign> yield; // 让行标志列表
  std::vector<Overlap> overlap; // 车道重叠区域列表
  std::vector<ClearArea> clear_area; // 清除区域列表
  std::vector<SpeedBump> speed_bump; // 速度突起路标列表
  std::vector<Road> road; // 道路列表
  std::vector<ParkingSpace> parking_space; // 停车位列表
  std::vector<PNCJunction> pnc_junction; // 平面交叉路口列表
  std::vector<RSU> rsu; // 路侧单元列表
  std::vector<OpenSpace> open_space; // 开放空间列表
  std::vector<Safetyisland> safetyisland; // 安全岛列表
};
 
// 地图配置信息结构体
struct MapConfig {
  double look_forward_time_sec = 0.0; // 向前看的时间（秒）
  double look_forward_long_distance = 0.0; // 向前看的长距离阈值
  double look_forward_short_distance = 0.0; // 向前看的短距离阈值
  double look_backward_distance = 0.0; // 向后看的距离阈值
 
  double replan_lateral_distance_threshold = 0.0; // 重新规划的横向距离阈值
  double replan_longitudinal_distance_threshold = 0.0; // 重新规划的纵向距离阈值
 
  double default_lane_width = 0.0; // 默认车道宽度
};
 
} // namespace PublishData
 
namespace boost {
namespace serialization {
 
// 序列化HdmapHeader结构体
template<class Archive>
void serialize(Archive & ar, PublishData::HdmapHeader &header,
            const unsigned int version) {
    ar & header.version;
    ar & header.date;
    ar & header.district;
    ar & header.generation;
    ar & header.rev_major;
    ar & header.rev_minor;
    ar & header.vendor;
    ar & header.projection;
    ar & header.left;
    ar & header.top;
    ar & header.right;
    ar & header.bottom;
}
 
// 序列化Projection结构体
template<class Archive>
void serialize(Archive & ar, PublishData::Projection &projection,
            const unsigned int version) {
    ar & projection.proj;
}
 
// 序列化Map结构体
template<class Archive>
void serialize(Archive & ar, PublishData::Map &map,
            const unsigned int version) {
    ar & map.header;
    ar & map.map_origin_point;
    ar & map.crosswalk;
    ar & map.junction;
    ar & map.lane;
    ar & map.stop_sign;
    ar & map.stop_line;
    ar & map.signal;
    ar & map.yield;
    ar & map.overlap;
    ar & map.clear_area;
    ar & map.speed_bump;
    ar & map.road;
    ar & map.parking_space;
    ar & map.pnc_junction;
    ar & map.rsu;
    ar & map.open_space;
}
 
// 序列化MapConfig结构体
template<class Archive>
void serialize(Archive & ar, PublishData::MapConfig &config,
            const unsigned int version) {
    ar & config.look_forward_time_sec;
    ar & config.look_forward_long_distance;
    ar & config.look_forward_short_distance;
    ar & config.look_backward_distance;
    ar & config.replan_lateral_distance_threshold;
    ar & config.replan_longitudinal_distance_threshold;
    ar & config.default_lane_width;
}
}
}
 
#endif // HDMAP_PUBLISH_H_