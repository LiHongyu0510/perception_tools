#ifndef CONTROL_XXN_H
#define CONTROL_XXN_H

//#include "../ControlBase.h"
#include "ControlBaseData.h"
#include "SoftwarePublish.h"
#include "CommonPublish.h"



namespace PublishData
{
    //2023-02-15 新版通讯协议 新增VCU 601码 更新MCU 制动协议
    /*** 主机通过VCU发送车辆的控制命令定义 ***/
    //PublishData::ControlCmdBase ControlCmdXXN;
    //PublishData::ChassisBase ChassisXXN;
    enum IPC_TurnMode_XXN
    {
        Mechine_mode_cmd_XXN = 0x00,
        Boost_mode_cmd_XXN = 0x10,
        Angle_control_cmd_XXN = 0x20,
        Boost_manual_angle_forbiden_cmd_XXN = 0x22,
        //  0： 机械模式
        // 0x 10：助力模式
        // 0x 20：角度控制模式
        // 0x 22：角度控制模式（解除手动干涉后的角度模式禁止）
    };
    // 转向指令==ok
    struct TurnCmdXXN
    {
        IPC_TurnMode_XXN iTurnmode; // ----iIPC_Turnmode; 转向工作模式 0x00:机械模式  0x10:助力模式  0x20:角度控制模式  0x22角度控制模式（解除手动干涉后的角度模式禁止）
        uint8_t iReserve6;                   //
        uint8_t iReserve7;  
        float fHingeAngle;          // 方向盘转角 （1度） ----iIPC_HingeAngle;
        uint8_t iCentring;          // 角度对中指令（仅限手动模式：对中：0x55   不对中0x00
        uint8_t iAngularSpdCtrl;    // 角速度控制
        uint8_t iXOR2;              // 异或校验
    };

    // 驱动指令xxn======   Modified 2023-02-16
    struct DriveCmdXXN
    {
        uint8_t iDriveMode; // 驾驶模式 iIPC_DriveMode 0：无效 1：自动模式 2：遥控模式 3：人工驾驶模式
        uint8_t iGearState; // 档位0: P挡，1: N挡，2: 前进挡，3: 倒车挡; ======对应于IPC_0x164: IPC_shift [小犀牛第二台样车：0：停车挡（P挡） 1：倒车挡（R挡） 2：空挡（N挡） 3：前进挡（D挡）] [小犀牛第一台样车：0：停车挡（P挡） 1：空挡（N挡） 2：前进挡（D挡） 3：倒车挡（R挡）]
        uint8_t iMotoControl_mode; //电机控制模式 0x0: Invalid  0x1: TorqueMode 0x2: SpeedMode（默认速度模式）0x3: Reserve    //IPC_motoControl_mode 0x0: Invalid  0x1: TorqueMode 0x2: SpeedMode（默认速度模式）0x3: Reserve
        uint16_t iMotorSpd; // 期望电机转速rpm  精度高1 max=7500; ======对应IPC_0x164: IPC_MotorSpd
        uint8_t iMortorTorque; //期望的电机转矩        

        uint8_t iXOR1; // 校验和
    };

    // 车辆的制动命令===========制动指令XXN  Modified 2023-02-16
    struct BrakeCmdXXN
    {

        bool bbrake_valid; // 制动有效性0：off  1：on======对应XXN制动请求IPC_Brake_req   0对应 (0x174)0x00,   1对应于(0x174)0x0a
        float fPressure_Req; // 制动强度  精度1 0~100======对应XXN制动请求IPC_CtrlBrkPct_Req  刹车开度请求  精度0.5 0~100 [小犀牛第二台样车]
        bool bHold_Req; // 驻车器使能0：off  1:on  ======对应IPC_0x174: IPC_Hold  0对应 (0x174)0x02 释放驻车,   1对应于(0x174)0x01 请求驻车
    };

    // 清扫功能命令===域控作业控制指令XXN======OK
    struct EquipmentCmdXXN
    {
        uint8_t iTurnlight_Enflg;    // 转向灯信号 0 : 关闭；1 : 左转；2：右转；3：左右双闪
        bool bHorn_Enflg;            // 喇叭信号  0:off 1：on
        bool bWork_Enflg;            // 清扫使能信号0:off 1：on
        bool bWaterMotor_EnSgn;      // 喷水电机使能信号（Driver4）0:off 1:on
        bool bDustVibrating_EnSgn;   // 振尘开启信号 0 : 关闭；1 : 开启
        bool bHeadLight_Enflg;       // 大灯信号 0:off 1:on
        bool bSweepingPushRod_EnSgn; // 扫盘推杆电机使能信号（Driver2） 0:off 1:on
        uint8_t iBucketLift_Req;     // 箱斗升降信号 0：不转动 1：箱斗上升 2：箱斗下降 3: 保留
        uint8_t iBucketRoll_Req;     // 箱斗翻收信号 0：不转动 1：箱斗翻开 2：箱斗收回 3: 保留
        uint8_t iLife;               // 生命值

        /*
        0：正常
        1：退出紧急状态
        主要针对防撞条安全停车后会恢复成为碰撞前的状态，但是车却会停止，添加的一个信号。
        连续发10帧“1：退出紧急状态”之后，需恢复“0：正常”否则第二次触发防撞条后车辆停一下就会马上继续行驶不利于安全
        */
    };

    /*** 车辆通过VCU发给主机的数据定义 ***/
    enum EPS_TX_Mode_XXN
    {
        Mechine_mode_XXN = 0x00,
        Boost_mode_XXN = 0x10,
        Angle_control_XXN = 0x20,
        Mechine_angle_forbiden_XXN = 0x01,
        Mechine_boost_forbiden_XXN = 0x01,
        Mechine_all_forbiden_XXN = 0x03,
        Boost_angle_forbiden_XXN = 0x13,
        Angle_boost_forbiden_XXN = 0x23,
        Boost_manual_angle_forbiden_XXN = 0x41
    };
    enum EPS_TX_Centring_XXN
    {
        Angle_centering_no_XXN = 0x00,    // 未对中
        Angle_centering_on_XXN = 0x11,    // 已进行对中
        Angle_centering_fail_XXN = 0x55,  // 对中失败
        Angle_centering_sucess_XXN = 0xee // 对中成功
    };
    // EPS角度反馈XXN======ok
    struct TurnStatusXXN
    {
        EPS_TX_Mode_XXN iEPS_TX_mode;         // 转向工作模式（0:机械模式  16：助力模式 32：角度控制模式 1：机械受限模式（角度禁止）
        float fEPS_TX_Torque;                 // 转盘力矩 精度0.1  -12.7--12.6
        uint8_t iEPS_TX_Fault1;               // 故障码1
        float fEPS_TX_Angle;                  // 角度   精度 1  -1024--1024
        EPS_TX_Centring_XXN iEPS_TX_centring; // 角度对中指令反馈
        uint8_t iEPS_TX_Fault2;               // 故障码2
        uint8_t iEPS_TX_XOR;                  // 异或校验值
    };

    // MCU status=======   MCU驱动反馈1---MCU_0x508   MCU驱动反馈2--MCU_0x509 XXN OK
    struct DriveStatusXXN
    {
        int iMCU_Actual_MotorTorque;    // 当前电机转矩 -120~120 精度1
        uint16_t iMCU_Actual_MotorSpd;  // 当前电机转速 rpm============ MCU_0x508  MCU_motorSpeed 精度 1rpm -15000 ---15000 rpm 偏移值 -15000
        uint8_t iMCU_Shift;             // MCU档位状态反馈  MCU_0x508  MCU_motorDirection 0：停车挡（P挡）or 空挡（N挡）1：前进挡（D挡）2：倒车挡（R挡） 3：保留                                                           xxn MCU档位状态反馈 0：前进挡（D挡）1：倒车挡（R挡）2：停车挡（P挡）
        uint8_t iMCU_Drive_Motor_Mode;  // 驱动电机运转模式,对应于 MCU_0x508 MCU_motorMode 0: 保留 1：TorqueMode 2：SpeedMode 3：保留
        uint8_t iMCU_Drive_Motor_Fault; // 驱动电机故障码,fault_list 对应于 MCU_0x508 MCU_St_Fault_motor 0: 保留 1：报警 2：降功率 3：故障
        uint8_t CAN_control_st;         // CAN控使能状态xxn新加，1：使能 0：禁止  对应于 MCU_0x508 MCU_St_enable
        uint8_t iMCU_LifeSignal;        // MCU生命信号  对应于 MCU_0x508 MCU_life
        float fMCU_Battery;             // 当前电池组电压 0.1 V  0--1000V  对应于 MCU_0x509 MCU_DCVoltage
        uint8_t iMCU_Drive_Motor_Temp;  // 驱动电机温度 1du 对应于 MCU_0x509 MCU_motorTemp
        uint8_t iMCU_Temp;              // MCU温度 1du  对应于 MCU_0x509 MCU_Temp
    };
    // VCU反馈的控制器信息，针对xxn VCU_0x22F 整车状态信息  VCU_0x601 VCU执行档位状态
    //struct VcuStatusXXN
    struct VcuStatusXXN
    {
        uint8_t iVCU_DriveMode_fb; // 驾驶模式反馈 0:手动 1:自动 2:遥控 3: 车辆二级故障退出 4: 车辆三级故障退出 5: IPC被动退出自动驾驶模式（脚踩制动踏板）6: IPC被动退出自动驾驶模式（手转动方向盘）7: IPC被动退出自动驾驶模式（急停按钮按下）8: IPC被动退出自动驾驶模式（IPC生命信号丢失0.5s）
        bool bVCU_PBrake_st;       // 驻车器紧急解除开关状态  0:off  1:on （保留，暂时未使用）
        // bool brake_pedal_st;       // 制动状态—机械制动
        bool bVCU_Hold_st;    // 驻车器状态  0:off  1:on （即拉手刹）
        bool bVCU_BumperF_st; // 防撞条状态 0:off  1:on
        bool bVCU_ESTOP_st;   // 急停按钮状态 0:off  1:on
        uint8_t iVCU_SOC;     // 电池荷电状态 0~100

        float fVCU_Acc_pedal_st; // 电子油门状态 0~100%  精度0.5%
        float fVCU_vehicleSpeed; // 车速 0.1km/h
        float fVCU_Milemeter;    // VCU车辆里程计 0.1km
        
        int iVCU_Prnd_st; // VCU执行档位状态  0x0: Invalid  0x1: P（停车挡）0x2: R (倒车挡）0x3: N (空挡）0x4: D (前进挡）
    };

    // VCU作业响应反馈XXN======OK
    struct EquipmentStatusXXN
    {
        uint8_t iVCU_Turnlight_st; // 转向灯状态  0 : 关闭；1 : 左转；2：右转；3：左右双闪
        bool bVCU_Horn_st;         // 喇叭状态 0:off 1:on
        bool bVCU_Work_st;         // 清扫状态 0：off  1:on
        bool bVCU_Water_st;        // 喷水状态 0:off 1:on
        bool bVCU_Vbr_st;          // 振尘状态 0:off 1:on
        bool bVCU_HeadLight_st;    // 大灯状态  0:off  1:on

        uint8_t iBucketLift_st;  // 箱斗升降状态 0：off 1：箱斗上升到位 2：箱斗下降到位 3: 保留
        uint8_t iBucketRoll_st;  // 箱斗翻收状态 0：off 1：箱斗翻开到位 2：箱斗收回到位 3: 保留
        uint8_t iVCU_DustBin_st; // 垃圾满溢状态 0~100% 1%
        uint8_t iVCU_FaultLevel; // VCU故障等级 0：正常 1：一级故障（轻微） 2：二级故障 3：三级故障（严重）

        float fVCU_DrvBrkPct_st;       // 刹车开度状态 0~100% 0.5%
        float fVCU_WaterTank_st;       // 水箱水位状态 0~100%
        float fVCU_LSideBrushAngle_fb; // 左边刷被挤压角度反馈 0~51 0.2°
        float fVCU_RSideBrushAngle_fb; // 右边刷被挤压角度反馈 0~51 0.2°

        uint8_t iVCU_IPC_OutDriveMode_fb; // IPC退出自动驾驶模式反馈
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
    };

    // VCU反馈的制动状态
    struct BrakeStatusXXN
    {

        uint8_t iDBS_System_Status; // 制动系统工作状态 0：解除制动模式 1：制动模式
        float fDBS_HP_Pressure; // DBS系统工作压力 0.01MPa  0~100  对应于 fVCU_DrvBrkPct_st;  // 刹车开度状态 0~100% 0.5%        
    };

    // VCU反馈的控制器信息

    // 遥控器状态
    struct IRCStatusXXN
    {
        uint8_t function1;     // 功能1：一个按键控制净水喷淋嘴的开关 7：off  20:on
        uint8_t function2;     // 功能2：一个按键同时控制四边刷、滚刷的升降，五刷升降同步控制 20:null 7:on 31:off
        uint8_t function3;     // 功能3：一个按键控制车辆垃圾翻斗的升降及倾倒 16:null 3:on 29:off
        uint8_t direction_CU;  // 转向控制 16:null 3~9 左转向 3最左   17～30右转向  30最右
        uint8_t Front_Back_CU; // 前后控制 16：null 3~9 前进 3最前    17～30后退   30 最后
        uint8_t speed_CU;      // 速度控制 16：null 3~9 速度加 3 最大   17～30速度减  30急刹车  默认初始速度1km/h
        uint16_t Kz_Life;      // 生命信号   驻车器 0 ：off  1 on

    };

    /*
    struct ControlCmdXXN : ControlCmdBase //ControlCmd
    {
        TurnCmdXXN turn_cmd;
        BrakeCmdXXN brake_cmd;
        DriveCmdXXN drive_cmd;
        EquipmentCmdXXN stEquipmentCmd;
        std::string status = "ok";
        std::string reason = "ok";
    };

    struct ChassisXXN : ChassisBase //VehicleStatus
    {
        TurnStatusXXN turn_status;
        BrakeStatusXXN brake_status;
        DriveStatusXXN drive_status;
        EquipmentStatusXXN equipment_status;
        VcuStatusXXN vcu_status;
        IRCStatusXXN irc_status;
    };
    */
    struct ControlCmdXXN : ControlCmdBase
    {
        TurnCmdXXN turn_cmd;
        BrakeCmdXXN brake_cmd;
        DriveCmdXXN drive_cmd;
        EquipmentCmdXXN equipment_cmd;
        std::string status = "ok";
        std::string reason = "ok";
    };

    struct ChassisXXN : ChassisBase
    {
        TurnStatusXXN turn_status;
        BrakeStatusXXN brake_status;
        DriveStatusXXN drive_status;
        EquipmentStatusXXN equipment_status;
        VcuStatusXXN vcu_status;
        //IrcIpcStatusXXN irc_ipc_status;
        IRCStatusXXN    irc_status;
    };
} // end namespace PublishData

namespace boost
{
    namespace serialization
    {

        template <class Archive>
        void serialize(Archive &ar, PublishData::TurnCmdXXN &turn_cmd, const unsigned int version)
        {
            ar &turn_cmd.iTurnmode;
            ar &turn_cmd.iReserve6;
            ar &turn_cmd.iReserve7;
            ar &turn_cmd.fHingeAngle;
            ar &turn_cmd.iCentring;
            ar &turn_cmd.iAngularSpdCtrl;
            ar &turn_cmd.iXOR2;
        }

        template <class Archive>
        void serialize(Archive &ar, PublishData::DriveCmdXXN &drive_cmd, const unsigned int version)
        {
            ar &drive_cmd.iDriveMode;
            ar &drive_cmd.iGearState;
            ar &drive_cmd.iMotorSpd;
            ar &drive_cmd.iMotoControl_mode;
            ar &drive_cmd.iMortorTorque;
            //ar &drive_cmd.bHold;
            ar &drive_cmd.iXOR1;
        }

        template <class Archive>
        void serialize(Archive &ar, PublishData::BrakeCmdXXN &brake_cmd, const unsigned int version)
        {
            ar &brake_cmd.bbrake_valid;  // 制动有效性
            ar &brake_cmd.fPressure_Req; // 制动踏板开度
            ar &brake_cmd.bHold_Req; // 驻车制动请求
        }

        template <class Archive>
        void serialize(Archive &ar, PublishData::EquipmentCmdXXN &equipment_cmd, const unsigned int version)
        {
            ar &equipment_cmd.iTurnlight_Enflg;
            ar &equipment_cmd.bHeadLight_Enflg;
            ar &equipment_cmd.bHorn_Enflg;
            ar &equipment_cmd.bWork_Enflg;
            ar &equipment_cmd.bDustVibrating_EnSgn;
            ar &equipment_cmd.iBucketLift_Req;
            ar &equipment_cmd.iBucketRoll_Req;
            ar &equipment_cmd.bSweepingPushRod_EnSgn;
            // ar &equipment_cmd.iReserve8;
            ar &equipment_cmd.bWaterMotor_EnSgn;
            ar &equipment_cmd.iLife;
        }

        template <class Archive>
        void serialize(Archive &ar, PublishData::DriveStatusXXN &mcu_status, const unsigned int version)
        {
            ar &mcu_status.iMCU_Shift;
            ar &mcu_status.CAN_control_st;
            ar &mcu_status.iMCU_Actual_MotorTorque;
            ar &mcu_status.iMCU_Actual_MotorSpd;
            ar &mcu_status.iMCU_Drive_Motor_Mode;
            ar &mcu_status.fMCU_Battery;
            ar &mcu_status.iMCU_Drive_Motor_Temp;
            ar &mcu_status.iMCU_Temp;
            ar &mcu_status.iMCU_Drive_Motor_Fault;
            ar &mcu_status.iMCU_LifeSignal;
        }

        template <class Archive>
        void serialize(Archive &ar, PublishData::EquipmentStatusXXN &equipment_status, const unsigned int version)
        {
            ar &equipment_status.iVCU_Turnlight_st;        // 转向灯状态  0 : 关闭；1 : 左转；2：右转；3：左右双闪
            ar &equipment_status.bVCU_HeadLight_st;        // 前大灯状态  0:off  1:on
            ar &equipment_status.bVCU_Horn_st;             // 喇叭状态 0:off 1:on
            ar &equipment_status.bVCU_Work_st;             // 清扫工作状态 0：off  1:on
            ar &equipment_status.bVCU_Water_st;            // 喷水状态 0:off 1:on
            ar &equipment_status.bVCU_Vbr_st;              // 振尘状态 0:off 1:on
            ar &equipment_status.iVCU_DustBin_st;          // 垃圾满溢状态 0~100% 1%
            ar &equipment_status.iBucketLift_st;           // 箱斗升降状态 0：无效 1：箱斗上升到位 2：箱斗下降到位 3: 保留
            ar &equipment_status.iBucketRoll_st;           // 箱斗翻收状态 0：无效 1：箱斗翻开到位 2：箱斗收回到位 3: 保留
            ar &equipment_status.iVCU_FaultLevel;          // VCU故障等级 0：正常 1：一级故障（轻微） 2：二级故障 3：三级故障（严重）
            ar &equipment_status.fVCU_WaterTank_st;        // 水箱水位状态 0~100%
            ar &equipment_status.fVCU_LSideBrushAngle_fb;  // 左边刷被挤压角度反馈 0~51 0.2°
            ar &equipment_status.fVCU_RSideBrushAngle_fb;  // 右边刷被挤压角度反馈 0~51 0.2°
            ar &equipment_status.iVCU_IPC_OutDriveMode_fb; // IPC退出自动驾驶模式反馈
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
        }

        template <class Archive>
        void serialize(Archive &ar, PublishData::BrakeStatusXXN &brake_status, const unsigned int version)
        {
            ar &brake_status.iDBS_System_Status; // 刹车反馈: 1：制动， 0：解除制动;

            ar &brake_status.fDBS_HP_Pressure; // 制动踏板开度反馈:0--100%，精度0.5%;
        }

        template <class Archive>
        void serialize(Archive &ar, PublishData::TurnStatusXXN &turn_status, const unsigned int version)
        {
            ar &turn_status.iEPS_TX_mode;     // 转向工作模式（0:机械模式  16：助力模式 32：角度控制模式 1：机械受限模式（角度禁止）
            ar &turn_status.fEPS_TX_Torque;   // 转盘力矩
            ar &turn_status.iEPS_TX_Fault1;   // 故障码1
            ar &turn_status.fEPS_TX_Angle;    // 角度
            ar &turn_status.iEPS_TX_centring; // 角度对中指令反馈
            ar &turn_status.iEPS_TX_Fault2;   // 故障码2
            ar &turn_status.iEPS_TX_XOR;      // 异或校验值
        }

        template <class Archive>
        void serialize(Archive &ar, PublishData::VcuStatusXXN &vcu_status, const unsigned int version)
        {
            ar &vcu_status.iVCU_DriveMode_fb; // 驾驶模式反馈 0:手动 1:自动 2:遥控 3:请求退出自动驾驶（二级故障） 4：退出自动驾驶（三级故障）
            ar &vcu_status.bVCU_PBrake_st;    // 驻车器紧急解除开关状态  0:off  1:on
            ar &vcu_status.bVCU_Hold_st;      // 驻车器状态  0:off  1:on
            ar &vcu_status.bVCU_BumperF_st;   // 防撞条状态 0:off  1:on
            ar &vcu_status.bVCU_ESTOP_st;     // 急停按钮状态 0:off  1:on
            ar &vcu_status.iVCU_SOC;          // 电池荷电状态 0~100
            // ar &vcu_status.acc_pct_fb;        // 油门踏板反馈-机械踏板
            ar &vcu_status.fVCU_Acc_pedal_st; // 电子油门状态 0~100%  精度0.5%
            ar &vcu_status.fVCU_vehicleSpeed; // 车速 0.1m/s
            ar &vcu_status.fVCU_Milemeter;    // VCU车辆里程计 0.1km

            
            ar &vcu_status.iVCU_Prnd_st;     //VCU挡位反馈  0x0: Invalid  0x1: P（停车挡）0x2: R (倒车挡）0x3: N (空挡）0x4: D (前进挡)
            // ar &vcu_status.fault_list; //
        }

        template <class Archive>
        void serialize(Archive &ar, PublishData::IRCStatusXXN &irc_status, const unsigned int version)
        {
            ar &irc_status.function1;     // 功能1：一个按键控制净水喷淋嘴的开关 7：off  20:on
            ar &irc_status.function2;     // 功能2：一个按键同时控制四边刷、滚刷的升降，五刷升降同步控制 20:null 7:on 31:off
            ar &irc_status.function3;     // 功能3：一个按键控制车辆垃圾翻斗的升降及倾倒 16:null 3:on 29:off
            ar &irc_status.direction_CU;  // 转向控制 16:null 3~9 左转向 3最左   17～30右转向  30最右
            ar &irc_status.Front_Back_CU; // 前后控制 16：null 3~9 前进 3最前    17～30后退   30 最后
            ar &irc_status.speed_CU;      // 速度控制 16：null 3~9 速度加 3 最大   17～30速度减  30急刹车  默认初始速度1km/h
            ar &irc_status.Kz_Life;       // 生命信号   驻车器 0 ：off  1 on
        }

        template <class Archive>
        void serialize(Archive &ar, PublishData::ControlCmdXXN &cmd, const unsigned int version)
        {
            ar &cmd.turn_cmd;
            ar &cmd.brake_cmd;
            ar &cmd.drive_cmd;
            ar &cmd.equipment_cmd;
            ar &cmd.status;
            ar &cmd.reason;
        }

        template <class Archive>
        void serialize(Archive &ar, PublishData::ChassisXXN &chassis_xxn, const unsigned int version)
        {
            ar &chassis_xxn.turn_status;      // 转向反馈
            ar &chassis_xxn.brake_status;     // 制动反馈
            ar &chassis_xxn.drive_status;     // MCU反馈
            ar &chassis_xxn.equipment_status; // 清扫系统反馈
            ar &chassis_xxn.vcu_status;      // 整车状态反馈
            ar &chassis_xxn.irc_status;       // IRC反馈
        }
    }
}

#endif // CONTROL_XXN_H