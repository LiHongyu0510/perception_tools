#ifndef CONTROL_XFX_H
#define CONTROL_XFX_H

#include "SoftwarePublish.h"
#include "ControlBaseData.h"

namespace PublishData
{

    /*** 主机通过VCU发送车辆的控制命令定义 ***/
    enum class IpcTurnMode
    {
        MECHINE_MODE = 0x00,
        BOOST_MODE = 0x10,
        ANGLE_CONTROL = 0x20,
        BOOST_MANUAL_ANGLE_FORBIDEN = 0x22,
        //         0： 机械模式
        // 0x 10：助力模式
        // 0x 20：角度控制模式
        // 0x 22：角度控制模式（解除手动干涉后的角度模式禁止）
    };

    struct TurnCmdXfx
    {
        IpcTurnMode turn_mode;              //转向工作模式
        uint8_t reserve6;                   //
        uint8_t reserve7;                   //
        float hinge_angle;                  //角度 （1度）
        uint8_t centring;                   //角度对中指令（仅限手动模式：对中：0x55   不对中0x00
        uint8_t angular_speed;              //角速度控制
        uint8_t xor2;                       //异或校验
    };

    //车辆的驾驶命令
    struct DriveCmdXfx
    {
        uint8_t drive_mode;                 //驾驶模式 iIPC_DriveMode 0：手控模式1：自动模式
        uint8_t gear_state;                 //档位 0：停车挡（P挡） 1：空挡（N挡） 2：前进挡（D挡） 3：倒车挡（R挡）
        uint8_t reserve1;                   //保留位
        uint16_t motor_speed;               //期望电机转速rpm  max=7500;
        float acceleration;                 //期望加速度m/ss  精度0.1
        float deceleration;                 //期望减速度m/ss  精度0.1
        bool hold;                          //驻车器使能0：off  1:on
        uint16_t reserve2;                  //保留位2
        uint8_t xor1;                       //校验和
    };

    //车辆的制动命令
    struct BrakecmdXfx
    {
        uint32_t reserve3;                  //保留位
        bool brake_valid;                   // DBS制动有效性0：off  1：on
        uint32_t reserve4;                  //保留位
        float pressure_req;                 // DBS请求制动压力MPa  精度0.01 0~8
        uint8_t reserve5;                   //保留位
    };

    //清扫功能命令
    struct EquipmentCmdXfx
    {
        uint8_t turn_light;                 //转向灯信号 0 : 关闭；1 : 左转；2：右转；3：左右双闪
        bool head_light;                    //前大灯信号 0:off 1:on
        bool horn;                          //喇叭信号  0:off 1：on
        bool work_light;                    //工作警示灯0:off 1：on
        bool bcm_enable;                    //线控BCM使能信号
        uint8_t bucket_lift_motor_direction;//箱斗升降电机方向信号 0：不转动 1：正转 2：反转
        uint8_t bucket_lift_motor_acc;      //箱斗升降电机油门信号 0~100 精度1
        int8_t bucket_roll_motor_acc;       //箱斗翻收电机油门信号 -100~100  精度1
        int8_t dust_vibrating_motor_acc;    //振尘电机油门信号 -100~100 精度1
        uint8_t main_brush_motor_acc;       //主刷和吸风电机油门信号 0~100 精度1
        uint8_t side_brush_motor_acc;       //边刷电机油门信号  0~100 精度1
        uint16_t emergency;

        /*
        0：正常
        1：退出紧急状态
        主要针对防撞条安全停车后会恢复成为碰撞前的状态，但是车却会停止，添加的一个信号。
        连续发10帧“1：退出紧急状态”之后，需恢复“0：正常”否则第二次触发防撞条后车辆停一下就会马上继续行驶不利于安全
        */

        bool brake_light;                   //刹车灯信号 0:off 1：on
        bool reverse_light;                 //倒车灯信号 0:off 1：on
        uint16_t reserve8;                  //
        bool sweeping_pushrod_enable;       //扫盘推杆电机使能信号（Driver2） 0:off 1:on
        bool suction_pushrod_enable;        //吸趴推杆电机使能信号（Driver3） 0:off 1:on
        bool water_motor_enable;            //喷水电机使能信号（Driver4）0:off 1:on
        uint8_t life;                       //生命值
    };

    /*** 车辆通过VCU发给主机的数据定义 ***/
    enum class EpsTxMode
    {
        MECHINE_MODE = 0x00,
        BOOST_MODE = 0x10,
        ANGLE_CONTROL = 0x20,
        MECHINE_ANGLE_FORBIDEN = 0x01,
        MECHINE_BOOST_FORBIDEN = 0x01,
        MECHINE_ALL_FORBIDEN = 0x03,
        BOOST_ANGLE_FORBIDEN = 0x13,
        ANGLE_BOOST_FORBIDEN = 0x23,
        BOOST_MANUAL_ANGLE_FORBIDEN = 0x41
    };

    enum class EpsTxCentring
    {
        ANGLE_CENTERING_NO = 0x00,          //未对中
        ANGLE_CENTERING_ON = 0x11,          //已进行对中
        ANGLE_CENTERING_FAIL = 0x55,        //对中失败
        ANGLE_CENTERING_SUCESS = 0xee       //对中成功
    };

    struct TurnStatusXfx
    {
        EpsTxMode eps_tx_mode;              //转向工作模式（0:机械模式  16：助力模式 32：角度控制模式 1：机械受限模式（角度禁止）
        float eps_tx_torque;                //转盘力矩
        uint8_t epx_tx_fault1;              //故障码1
        float eps_tx_angle;                 //角度
        EpsTxCentring eps_tx_centring;      //角度对中指令反馈
        uint8_t eps_tx_fault2;              //故障码2
        uint8_t eps_tx_xor;                 //异或校验值
    };

    // MCU status
    struct DriveStatusXfx
    {
        uint8_t mcu_drive_mode;             //MCU驱动模式反馈 0：手控模式1：自动模式
        uint8_t mcu_shift;                  // MCU档位状态反馈 0：停车挡（P挡）1：空挡（N挡）2：前进挡（D挡）3：倒车挡（R挡）
        bool mcu_reserve1;                  //
        bool mcu_brake_state;               //刹车踏板状态（保留，暂时未使用）
        uint16_t mcu_actual_motor_speed;    //当前电机转速 rpm
        float mcu_battery;                  // 当前电池组电压 0.1 V
        uint8_t mcu_drive_motor_temp;       //驱动电机温度 1du
        uint8_t mcu_drive_motor_fault;      //驱动电机故障码
        uint8_t mcu_data_checksum1;         // MCU校验和1
    };

    struct EquipmentStatusXfx
    {
        uint8_t turn_light;                 //转向灯状态  0 : 关闭；1 : 左转；2：右转；3：左右双闪
        bool head_light;                    //前大灯状态  0:off  1:on
        bool horn;                          //喇叭状态 0:off 1:on
        bool brake_light;                   //刹车灯状态 0:off 1:on
        bool reverse_light;                 //倒车灯状态 0:off  1:on
        uint8_t fault_level;                // VCU故障等级 0：正常 1：一级故障（轻微） 2：二级故障 3：三级故障（严重）
        float water_tank;                   //水箱水位状态 0~100%
        float left_brush_angle;             //左边刷被挤压角度反馈 0~51 0.2°
        float right_brush_angle;            //右边刷被挤压角度反馈 0~51 0.2°
        uint8_t bucket_lift_position;       //箱斗升降位置反馈 0~100% 1%
        uint8_t bucket_roll_position;       //箱斗翻收位置反馈  0~100% 1%
        uint8_t sweep_pushrod_position;     //扫盘推杆电机上升下降位置反馈（保留） 0~100% 1%
        uint8_t ipc_exit_drive_mode;        // IPC退出自动驾驶模式反馈
                                            /*
                                            0：IPC自动驾驶模式
                                            1：IPC主动退出自动驾驶模式/未进入自动驾驶s
                                            2：IPC被动退出自动驾驶模式（急停按钮按下）
                                            3：IPC被动退出自动驾驶模式（IPC生命信号丢失0.5s）
                                            4：IPC被动退出自动驾驶模式（脚踩刹车踏板）
                                            5：IPC被动退出自动驾驶模式（脚踩油门踏板）
                                            6：IPC被动退出自动驾驶模式（手转动方向盘）
                                            7：IPC被动退出自动驾驶模式（车辆出现二级故障）
                                            8：IPC被动退出自动驾驶模式（车辆出现三级故障）
                                            9：IPC被动退出自动驾驶模式（传感器故障）
                                            其他：保留
                                            */
        bool vcu_work_light;                //工作警示灯状态 0：off  1:on
        bool vcu_brake;                     //刹车踏板状态 0:off  1:on （脚刹）
    };

    // VCU反馈的制动状态
    struct BrakeStatusXfx
    {
        uint8_t dbs_system_status;          // DBS系统工作状态 0：正常液压制动模式 1：排液模式 2：工作故障 3： Reserved
        uint16_t dbs_reserved1;             //保留数据位
        float dbs_hp_pressure;              // DBS系统工作压力 0.01MPa  0~8
        uint8_t dbs_fault_code;             // DBS故障码
                                            /*
                                            0x00:无故障
                                            0x01:油压传感器故障（第一位故障）
                                            0x02：系统供电不足（第二位故障）
                                            0x04：控制器温度过高（第三位故障）
                                            0x08：电机故障（第四位故障）
                                            0x10：控制器自身故障（第五位故障）
                                            0x20: 油压指令报文丢失故障（第六位故障）
                                            */
        uint32_t dbs_reserve2;
    };

    // VCU反馈的控制器信息
    struct VcuStatusXfx
    {
        uint8_t drive_mode;                 //驾驶模式反馈 0:手动 1:自动 2:遥控 3:请求退出自动驾驶（二级故障） 4：退出自动驾驶（三级故障）
        bool brake;                         //驻车器紧急解除开关状态  0:off  1:on （保留，暂时未使用）
        bool hold;                          //驻车器状态  0:off  1:on （即拉手刹）
        bool bumper;                        //防撞条状态 0:off  1:on
        bool estop;                         //急停按钮状态 0:off  1:on
        uint8_t soc;                        //电池荷电状态 0~100
        float acc_pedal;                    //电子油门状态 0~100%  精度0.4%
        float vehicle_speed;                //车速 0.1m/s
        float milemeter;                    // VCU车辆里程计 0.1km
        uint8_t vcu_version_p;              //项目组统一编号P   0~3，如P为1，M为2，S为1，则版本号为V1.2.1
        uint8_t vcu_version_m;              //程序主版本号M  0~3，如P为1，M为2，S为1，则版本号为V1.2.1
        uint8_t vcu_version_s;              //程序次版本号S 0~15，如P为1，M为2，S为1，则版本号为V1.2.1
    };

    //遥控器状态
    struct IrcIpcStatusXfx
    {
        uint8_t function1;                  //功能1：一个按键控制净水喷淋嘴的开关 7：off  20:on
        uint8_t function2;                  //功能2：一个按键同时控制四边刷、滚刷的升降，五刷升降同步控制 20:null 7:on 31:off
        uint8_t function3;                  //功能3：一个按键控制车辆垃圾翻斗的升降及倾倒 16:null 3:on 29:off
        uint8_t direction;                  //转向控制 16:null 3~9 左转向 3最左   17～30右转向  30最右
        uint8_t front_back;                 //前后控制 16：null 3~9 前进 3最前    17～30后退   30 最后
        uint8_t speed;                      //速度控制 16：null 3~9 速度加 3 最大   17～30速度减  30急刹车  默认初始速度1km/h
        uint16_t kz_life;                   //生命信号   驻车器 0 ：off  1 on
    };

    struct ControlCmdXfx : ControlCmdBase
    {
        TurnCmdXfx turn_cmd;
        BrakecmdXfx brake_cmd;
        DriveCmdXfx drive_cmd;
        EquipmentCmdXfx equipment_cmd;
        std::string status = "ok";
        std::string reason = "ok";
    };

    struct ChassisXfx : ChassisBase
    {
        TurnStatusXfx turn_status;
        BrakeStatusXfx brake_status;
        DriveStatusXfx drive_status;
        EquipmentStatusXfx equipment_status;
        VcuStatusXfx vcu_status;
        IrcIpcStatusXfx irc_ipc_status;
    };
}


////////////////////////////////////////////////////////////////////////////////////
namespace boost
{
    namespace serialization
    {

        template <class Archive>
        void serialize(Archive &ar, PublishData::TurnCmdXfx &turn_cmd, const unsigned int version)
        {
            ar &turn_cmd.turn_mode;
            ar &turn_cmd.reserve6;
            ar &turn_cmd.reserve7;
            ar &turn_cmd.hinge_angle;
            ar &turn_cmd.centring;
            ar &turn_cmd.angular_speed;
            ar &turn_cmd.xor2;
        }

        template <class Archive>
        void serialize(Archive &ar, PublishData::DriveCmdXfx &drive_cmd, const unsigned int version)
        {
            ar &drive_cmd.drive_mode;
            ar &drive_cmd.gear_state;
            ar &drive_cmd.reserve1;
            ar &drive_cmd.motor_speed;
            ar &drive_cmd.acceleration;
            ar &drive_cmd.deceleration;
            ar &drive_cmd.hold;
            ar &drive_cmd.reserve2;
            ar &drive_cmd.xor1;
        }

        template <class Archive>
        void serialize(Archive &ar, PublishData::BrakecmdXfx &brake_cmd, const unsigned int version)
        {
            ar &brake_cmd.reserve3;     // 刹车反馈
            ar &brake_cmd.brake_valid;  // 车速反馈
            ar &brake_cmd.reserve4;     // 油门反馈
            ar &brake_cmd.pressure_req; // 转向指令反馈
            ar &brake_cmd.reserve5;     // 转向角速度反馈
        }

        template <class Archive>
        void serialize(Archive &ar, PublishData::EquipmentCmdXfx &equipment_cmd, const unsigned int version)
        {
            ar &equipment_cmd.turn_light;
            ar &equipment_cmd.head_light;
            ar &equipment_cmd.horn;
            ar &equipment_cmd.work_light;
            ar &equipment_cmd.bcm_enable;
            ar &equipment_cmd.bucket_lift_motor_direction;
            ar &equipment_cmd.bucket_lift_motor_acc;
            ar &equipment_cmd.bucket_roll_motor_acc;
            ar &equipment_cmd.dust_vibrating_motor_acc;
            ar &equipment_cmd.main_brush_motor_acc;
            ar &equipment_cmd.side_brush_motor_acc;
            ar &equipment_cmd.emergency;
            ar &equipment_cmd.brake_light;
            ar &equipment_cmd.reverse_light;
            ar &equipment_cmd.reserve8;
            ar &equipment_cmd.sweeping_pushrod_enable;
            ar &equipment_cmd.suction_pushrod_enable;
            ar &equipment_cmd.water_motor_enable;
            ar &equipment_cmd.life;
        }

        template <class Archive>
        void serialize(Archive &ar, PublishData::DriveStatusXfx &mcu_status, const unsigned int version)
        {
            ar &mcu_status.mcu_drive_mode;
            ar &mcu_status.mcu_shift;
            ar &mcu_status.mcu_reserve1;
            ar &mcu_status.mcu_brake_state;
            ar &mcu_status.mcu_actual_motor_speed;
            ar &mcu_status.mcu_battery;
            ar &mcu_status.mcu_drive_motor_temp;
            ar &mcu_status.mcu_drive_motor_fault;
            ar &mcu_status.mcu_data_checksum1;
        }

        template <class Archive>
        void serialize(Archive &ar, PublishData::EquipmentStatusXfx &equipment_status, const unsigned int version)
        {
            ar &equipment_status.turn_light;        //转向灯状态  0 : 关闭；1 : 左转；2：右转；3：左右双闪
            ar &equipment_status.head_light;        //前大灯状态  0:off  1:on
            ar &equipment_status.horn;             //喇叭状态 0:off 1:on
            ar &equipment_status.brake_light;       //刹车灯状态 0:off 1:on
            ar &equipment_status.reverse_light;     //倒车灯状态 0:off  1:on
            ar &equipment_status.fault_level;          // VCU故障等级 0：正常 1：一级故障（轻微） 2：二级故障 3：三级故障（严重）
            ar &equipment_status.water_tank;        //水箱水位状态 0~100%
            ar &equipment_status.left_brush_angle;  //左边刷被挤压角度反馈 0~51 0.2°
            ar &equipment_status.right_brush_angle;  //右边刷被挤压角度反馈 0~51 0.2°
            ar &equipment_status.bucket_lift_position;    //箱斗升降位置反馈 0~100% 1%
            ar &equipment_status.bucket_roll_position;    //箱斗翻收位置反馈  0~100% 1%
            ar &equipment_status.sweep_pushrod_position; //扫盘推杆电机上升下降位置反馈（保留） 0~100% 1%
            ar &equipment_status.ipc_exit_drive_mode; // IPC退出自动驾驶模式反馈
                                                            /*
                                                            0：IPC自动驾驶模式
                                                            1：IPC主动退出自动驾驶模式
                                                            2：IPC被动退出自动驾驶模式（急停按钮按下）
                                                            3：IPC被动退出自动驾驶模式（IPC生命信号丢失0.5s）
                                                            4：IPC被动退出自动驾驶模式（脚踩刹车踏板）
                                                            5：IPC被动退出自动驾驶模式（脚踩油门踏板）
                                                            6：IPC被动退出自动驾驶模式（手转动方向盘）
                                                            7：IPC被动退出自动驾驶模式（车辆出现二级故障）
                                                            8：IPC被动退出自动驾驶模式（车辆出现三级故障）
                                                            9：IPC被动退出自动驾驶模式（传感器故障）
                                                            其他：保留
                                                            */
            ar &equipment_status.vcu_work_light;          //工作警示灯状态 0：off  1:on
            ar &equipment_status.vcu_brake;            //刹车踏板状态 0:off  1:on
        }

        template <class Archive>
        void serialize(Archive &ar, PublishData::BrakeStatusXfx &brake_status, const unsigned int version)
        {
            ar &brake_status.dbs_system_status; // 刹车反馈
            ar &brake_status.dbs_reserved1;     // 车速反馈
            ar &brake_status.dbs_hp_pressure;   // 油门反馈
            ar &brake_status.dbs_fault_code;    // 转向指令反馈
            ar &brake_status.dbs_reserve2;     // 转向角速度反馈
        }

        template <class Archive>
        void serialize(Archive &ar, PublishData::TurnStatusXfx &turn_status, const unsigned int version)
        {
            ar &turn_status.eps_tx_mode;     //转向工作模式（0:机械模式  16：助力模式 32：角度控制模式 1：机械受限模式（角度禁止）
            ar &turn_status.eps_tx_torque;   //转盘力矩
            ar &turn_status.epx_tx_fault1;   //故障码1
            ar &turn_status.eps_tx_angle;    //角度
            ar &turn_status.eps_tx_centring; //角度对中指令反馈
            ar &turn_status.eps_tx_fault2;   //故障码2
            ar &turn_status.eps_tx_xor;      //异或校验值
        }

        template <class Archive>
        void serialize(Archive &ar, PublishData::VcuStatusXfx &vcu_status, const unsigned int version)
        {
            ar &vcu_status.drive_mode; //驾驶模式反馈 0:手动 1:自动 2:遥控 3:请求退出自动驾驶（二级故障） 4：退出自动驾驶（三级故障）
            ar &vcu_status.brake;    //驻车器紧急解除开关状态  0:off  1:on
            ar &vcu_status.hold;      //驻车器状态  0:off  1:on
            ar &vcu_status.bumper;   //防撞条状态 0:off  1:on
            ar &vcu_status.estop;     //急停按钮状态 0:off  1:on
            ar &vcu_status.soc;          //电池荷电状态 0~100
            ar &vcu_status.acc_pedal; //电子油门状态 0~100%  精度0.4%
            ar &vcu_status.vehicle_speed; //车速 0.1m/s
            ar &vcu_status.milemeter;    // VCU车辆里程计 0.1km
            ar &vcu_status.vcu_version_p;    //项目组统一编号P   0~3，如P为1，M为2，S为1，则版本号为V1.2.1
            ar &vcu_status.vcu_version_m;    //程序主版本号M  0~3，如P为1，M为2，S为1，则版本号为V1.2.1
            ar &vcu_status.vcu_version_s;    //程序次版本号S 0~15，如P为1，M为2，S为1，则版本号为V1.2.1
        }

        template <class Archive>
        void serialize(Archive &ar, PublishData::IrcIpcStatusXfx &irc_status, const unsigned int version)
        {
            ar &irc_status.function1;     // 功能1：一个按键控制净水喷淋嘴的开关 7：off  20:on
            ar &irc_status.function2;     // 功能2：一个按键同时控制四边刷、滚刷的升降，五刷升降同步控制 20:null 7:on 31:off
            ar &irc_status.function3;     // 功能3：一个按键控制车辆垃圾翻斗的升降及倾倒 16:null 3:on 29:off
            ar &irc_status.direction;  // 转向控制 16:null 3~9 左转向 3最左   17～30右转向  30最右
            ar &irc_status.front_back; // 前后控制 16：null 3~9 前进 3最前    17～30后退   30 最后
            ar &irc_status.speed;      // 速度控制 16：null 3~9 速度加 3 最大   17～30速度减  30急刹车  默认初始速度1km/h
            ar &irc_status.kz_life;       // 生命信号   驻车器 0 ：off  1 on
        }

        template <class Archive>
        void serialize(Archive &ar, PublishData::ControlCmdXfx &cmd, const unsigned int version)
        {
            ar &cmd.turn_cmd;
            ar &cmd.brake_cmd;
            ar &cmd.drive_cmd;
            ar &cmd.equipment_cmd;
            ar &cmd.status;
            ar &cmd.reason;
        }

        template <class Archive>
        void serialize(Archive &ar, PublishData::ChassisXfx &chassis_xfx, const unsigned int version)
        {
            ar &chassis_xfx.turn_status;      // 车速反馈
            ar &chassis_xfx.brake_status;     // 油门反馈
            ar &chassis_xfx.drive_status;     // MCU反馈
            ar &chassis_xfx.equipment_status; // MCU反馈
            ar &chassis_xfx.vcu_status;      // 刹车反馈
            ar &chassis_xfx.irc_ipc_status;       // IRC反馈
        }
    }
}

#endif // CONTROL_XFX_H
