#ifndef CONTROL_HAIDE_H
#define CONTROL_HAIDE_H

#include "ControlBaseData.h"
#include "SoftwarePublish.h"

namespace PublishData
{

    /*** 主机通过VCU发送车辆的控制命令定义 ***/
    //车辆转向命令
    struct TurnCmd_HaiDe
    {
        uint8_t iTurnWorkMode;    //转向工作模式（海德预留）
        uint8_t iOilPumpFlag;     //油泵标志位（海德预留）
        float fLeftValueOpening;  //左转阀口开度
        float fRightValueOpening; //右转阀口开度
        uint16_t iOilRotateSpeed; //油泵实际转速
    };

    //车辆的驾驶命令
    struct DriveCmd_HaiDe
    {
        uint8_t iDriveMode;     //驾驶模式
        uint8_t iGearState;     //档位状态
        uint8_t iAccPedalState; //油门踏板状态（海德预留）
        uint8_t iSeatState;     //司机座位占用（海德预留）
        float fACCValueOpening; //油门开度
    };

    //车辆的制动命令
    struct BrakeCmd_HaiDe
    {
        uint8_t iBrakeState;         //制动状态（海德预留）
        uint8_t iEPBReqLongBrake;    // EPB外部请求长时间驻车（海德为防溜车功能使能信号）
        uint8_t iEPBReqTempBrake;    // EPB外部请求临停（海德预留）
        float fBrakePedalDynamic;    //制动踏板力度
        uint16_t iLongBrakeAirPress; //驻车气压（海德预留）
        uint16_t iTempBrakeAirPress; //临停气压（海德预留）
    };

    //车灯控制命令
    struct LightCmd_HaiDe
    {
        uint8_t iLeftTurnState;    //左转向灯
        uint8_t iRightTurnState;   //右转向灯
        uint8_t iWarningState;     //作业警告灯
        uint8_t iSmallLightState;  //小灯(示廊灯)（海德示廓灯）
        uint8_t iBigLightState;    //大灯（海德预留）
        uint8_t iBrakeLightState;  //刹车灯
        uint8_t iFogLightState;    //雾灯（海德预留）
        uint8_t iHornState;        //喇叭开关指示灯（海德预留）
        uint8_t iWiperState;       //雨刷状态指示灯（海德预留）
        uint8_t iDetergentState;   //洗涤剂状态指示灯（海德预留）
        uint8_t iNearLightState;   //近光灯
        uint8_t iFarLightState;    //远光灯
        uint8_t iBothFlashState;   //双闪灯（海德预留）
        uint8_t iBackLightState;   //倒车灯
        uint8_t iFrontDoorState;   //前面灯（海德预留）
        uint8_t iMidDoorState;     //中门灯（海德预留）
        uint8_t iSensorPowerState; //传感器电源开关（海德预留）
    };

    //清扫功能命令
    struct SweepFunCmd_HaiDe
    {
        uint8_t iRubbishBinLift;        //垃圾桶提升请求
        uint8_t iRubbishBinReturn;      //垃圾桶回位请求
        uint8_t iSweepBrushLift;        //扫盘提升（海德预留）
        uint8_t iSweepBrushOpen;        //扫盘开闭（海德预留）
        uint8_t iSweepBrushMode;        //扫盘清扫模式（海德为工作模式）
        uint8_t iSweepBrushRotateState; //扫盘旋转使能（海德预留）
        uint8_t iSprayWaterState;       //喷水使能（海德预留）
        uint8_t iShakeState;            //震打使能（海德预留）
        uint8_t iFanState;              //风机使能（海德预留）
        uint8_t iUploadWorkState;       //上装工作使能
        float fSweepBrushRotateSpeed;   //扫刷旋转快慢速度（海德预留）
        float fSprayWaterYield;         //喷水量大小（海德预留）
        float fFanFrequency;            //风机频率大小
    };

    // VCU反馈的转向信息
    struct TurnStatus_HaiDe
    {
        uint8_t iTurnWorkMode; //转向工作状态反馈（海德预留）
        // 9020反馈出来的自动驾驶模式（用于检查9020是否进入自动驾驶模式）
        uint8_t iMC9020DriveMode;     //自动驾驶模式反馈
        uint8_t iOilPumpFlag;         //油泵标志位反馈（海德预留）
        float fLeftTurnValueOpening;  //左转阀口开度反馈（海德预留）
        float fRightTurnValueOpening; //右转阀口开度反馈（海德预留）
        double dSpliceAngle;          //铰接角角度反馈
        uint8_t iLifeSignal;          //生命信号
    };

    // VCU反馈的驾驶状态
    struct DriveStatus_HaiDe
    {
        uint8_t iDriveMode;           //驾驶模式反馈
        uint8_t iGearState;           //档位状态反馈
        uint8_t iAccPedalState;       //油门踏板开关反馈（海德预留）
        uint8_t iSeatState;           //司机座位占用反馈（海德预留）
        uint8_t iClearAutoDriveState; //清除自动驾驶模式反馈（0：恢复自动驾驶模式，1：有人工介入，退出自动驾驶模式）
        float fOilValueOpening;       //油门开度反馈
        double dVehicleSpeed;         //车速反馈
    };

    // VCU反馈的制动状态
    struct BrakeStatus_HaiDe
    {
        uint8_t iBrakeState;         //制动状态反馈（海德预留）
        uint8_t iBrakePedalState;    //制动踏脚板开关信号反馈（海德预留）
        uint8_t iEPBReqLongBrake;    // EPB外部请求长时间驻车反馈（海德为防溜车功能使能反馈）
        uint8_t iEPBReqTempBrake;    // EPB外部请求临停反馈（海德预留）
        uint8_t iEmergencyStopState; //急停开关反馈（海德预留）
        uint8_t iHandBrakeState;     //手刹状态反馈（海德预留）
        float fBrakePedalDynamic;    //制动踏板力度反馈
        uint16_t iLongBrakeAirPress; //驻车气压反馈（海德预留）
        uint16_t iTempBrakeAirPress; //临停气压反馈（海德预留）
    };

    // VCU反馈的指示灯信息
    struct LightStatus_HaiDe
    {
        uint8_t iLeftTurnState;    //左转向灯反馈
        uint8_t iRightTurnState;   //右转向灯反馈
        uint8_t iWarningState;     //作业警告灯反馈（海德预留）
        uint8_t iSmallLightState;  //小灯(示廊灯)反馈（海德为示廓灯）
        uint8_t iBigLightState;    //大灯反馈（海德预留）
        uint8_t iBrakeLightState;  //刹车灯反馈
        uint8_t iFogLightState;    //雾灯反馈（海德预留）
        uint8_t iHornState;        //喇叭开关指示灯反馈（海德预留）
        uint8_t iWiperState;       //雨刷状态指示灯反馈（海德预留）
        uint8_t iDetergentState;   //洗涤剂状态指示灯反馈（海德预留）
        uint8_t iNearLightState;   //近光灯反馈
        uint8_t iFarLightState;    //远光灯反馈
        uint8_t iBothFlashState;   //双闪灯反馈（海德预留）
        uint8_t iBackLightState;   //倒车灯反馈
        uint8_t iFrontDoorState;   //前面灯反馈（海德预留）
        uint8_t iMidDoorState;     //中门灯反馈（海德预留）
        uint8_t iSensorPowerState; //传感器电源开关反馈（海德预留）
        uint8_t iBatteryFault;     //电池故障等级反馈（海德预留）
        uint8_t iBatteryState;     //电池状态反馈（海德预留）
        float fBatteryRemaining;   //电池剩余电量反馈（海德为State of charge充电状态）
        float fOdometer;           //已行驶里程反馈（海德预留）
    };

    // VCU反馈的清扫功能信息
    struct SweepFunStatus_HaiDe
    {
        uint8_t iRubbishBinLift;        //垃圾桶提升请求反馈
        uint8_t iRubbishBinReturn;      //垃圾桶回位请求反馈
        uint8_t iSweepBrushLift;        //扫盘提升反馈（海德预留）
        uint8_t iSweepBrushOpen;        //扫盘开闭反馈（海德预留）
        uint8_t iSweepBrushMode;        //扫盘清扫模式反馈（海德为工作模式反馈）
        uint8_t iUploadWorkState;       //上装工作使能反馈
        uint8_t iSweepBrushRotateState; //扫盘旋转使能反馈（海德预留）
        uint8_t iSprayWaterState;       //喷水使能反馈（海德预留）
        uint8_t iShakeState;            //震打使能反馈（海德预留）
        uint8_t iFanState;              //风机使能反馈（海德预留）
        float fSweepBrushRotateSpeed;   //扫刷旋转快慢速度反馈（海德预留）
        float fSprayWaterYield;         //喷水量大小反馈（海德预留）
        float fFanFrequency;            //风机频率大小反馈
    };

    // VCU反馈的控制器信息
    struct ControllerStatus_HaiDe
    {
        uint8_t iDCDC12VState;     // DCDC12V故障状态反馈（海德预留）
        uint8_t iDCDC24VState;     // DCDC24V故障状态反馈（海德预留）
        uint8_t iFanWorkState;     //风机工作状态反馈（海德预留）
        uint8_t iOilPumpWorkState; //油泵工作状态反馈（海德预留）
        uint8_t iMotorFaultCode;   //风机/油泵电机故障码反馈（海德预留）
        uint8_t iBMSFaultCode;     // BMS故障码反馈（海德预留）
        uint16_t iOilRotateSpeed;  //油泵实际转速反馈
        uint8_t iVCUVersionH;      // VCU版本号高位
        uint8_t iVCUVersionL;      // VCU版本号低位
    };

    struct ControlCmd_HaiDe : ControlCmdBase
    {
        TurnCmd_HaiDe stTurnCmd;
        BrakeCmd_HaiDe stBrakeCmd;
        DriveCmd_HaiDe stDriveCmd;
        LightCmd_HaiDe stLightCmd;
        SweepFunCmd_HaiDe stSweepFunCmd;
        std::string status = "ok";
        std::string reason = "ok";
    };

    struct VehicleStatus_HaiDe : ChassisBase
    {
        TurnStatus_HaiDe stTurnStatus;
        BrakeStatus_HaiDe stBrakeStatus;
        DriveStatus_HaiDe stDriveStatus;
        LightStatus_HaiDe stLightStatus;
        SweepFunStatus_HaiDe stSweepFunStatus;
        ControllerStatus_HaiDe stCtrlStatus;
    };
} // end namespace PublishData

namespace boost
{
    namespace serialization
    {

        /* Control Cmd */
        template <class Archive>
        void serialize(Archive &ar, PublishData::TurnCmd_HaiDe &stTurnCmd, const unsigned int version)
        {
            ar &stTurnCmd.fLeftValueOpening;
            ar &stTurnCmd.fRightValueOpening;
            ar &stTurnCmd.iOilPumpFlag;
            ar &stTurnCmd.iOilRotateSpeed;
            ar &stTurnCmd.iTurnWorkMode;
        }

        template <class Archive>
        void serialize(Archive &ar, PublishData::DriveCmd_HaiDe &stBrakeCmd, const unsigned int version)
        {
            ar &stBrakeCmd.fACCValueOpening;
            ar &stBrakeCmd.iAccPedalState;
            ar &stBrakeCmd.iDriveMode;
            ar &stBrakeCmd.iGearState;
            ar &stBrakeCmd.iSeatState;
        }

        template <class Archive>
        void serialize(Archive &ar, PublishData::BrakeCmd_HaiDe &stDriveCmd, const unsigned int version)
        {
            ar &stDriveCmd.fBrakePedalDynamic; // 刹车反馈
            ar &stDriveCmd.iBrakeState;        // 车速反馈
            ar &stDriveCmd.iEPBReqLongBrake;   // 油门反馈
            ar &stDriveCmd.iEPBReqTempBrake;   // 转向指令反馈
            ar &stDriveCmd.iLongBrakeAirPress; // 转向角速度反馈
            ar &stDriveCmd.iTempBrakeAirPress; // 风机频率反馈
        }

        template <class Archive>
        void serialize(Archive &ar, PublishData::LightCmd_HaiDe &stLightCmd, const unsigned int version)
        {
            ar &stLightCmd.iBackLightState;
            ar &stLightCmd.iBigLightState;
            ar &stLightCmd.iBothFlashState;
            ar &stLightCmd.iBrakeLightState;
            ar &stLightCmd.iDetergentState;
            ar &stLightCmd.iFarLightState;
            ar &stLightCmd.iFogLightState;
            ar &stLightCmd.iFrontDoorState;
            ar &stLightCmd.iHornState;
            ar &stLightCmd.iLeftTurnState;
            ar &stLightCmd.iMidDoorState;
            ar &stLightCmd.iNearLightState;
            ar &stLightCmd.iRightTurnState;
            ar &stLightCmd.iSensorPowerState;
            ar &stLightCmd.iSmallLightState;
            ar &stLightCmd.iWarningState;
            ar &stLightCmd.iWiperState;
        }

        template <class Archive>
        void serialize(Archive &ar, PublishData::SweepFunCmd_HaiDe &stSweepFunCmd, const unsigned int version)
        {
            ar &stSweepFunCmd.fFanFrequency;
            ar &stSweepFunCmd.fSprayWaterYield;
            ar &stSweepFunCmd.fSweepBrushRotateSpeed;
            ar &stSweepFunCmd.iFanState;
            ar &stSweepFunCmd.iRubbishBinLift;
            ar &stSweepFunCmd.iRubbishBinReturn;
            ar &stSweepFunCmd.iShakeState;
            ar &stSweepFunCmd.iSprayWaterState;
            ar &stSweepFunCmd.iSweepBrushLift;
            ar &stSweepFunCmd.iSweepBrushMode;
            ar &stSweepFunCmd.iSweepBrushOpen;
            ar &stSweepFunCmd.iSweepBrushRotateState;
            ar &stSweepFunCmd.iUploadWorkState;
        }

        /* Vehicle Status */
        template <class Archive>
        void serialize(Archive &ar, PublishData::TurnStatus_HaiDe &status, const unsigned int version)
        {
            ar &status.iTurnWorkMode; //转向工作状态反馈（海德预留）
            // 9020反馈出来的自动驾驶模式（用于检查9020是否进入自动驾驶模式）
            ar &status.iMC9020DriveMode;       //自动驾驶模式反馈
            ar &status.iOilPumpFlag;           //油泵标志位反馈（海德预留）
            ar &status.fLeftTurnValueOpening;  //左转阀口开度反馈（海德预留）
            ar &status.fRightTurnValueOpening; //右转阀口开度反馈（海德预留）
            ar &status.dSpliceAngle;           //铰接角角度反馈
            ar &status.iLifeSignal;            //生命信号
        }

        template <class Archive>
        void serialize(Archive &ar, PublishData::BrakeStatus_HaiDe &status, const unsigned int version)
        {
            ar &status.iBrakeState;         //制动状态反馈（海德预留）
            ar &status.iBrakePedalState;    //制动踏脚板开关信号反馈（海德预留）
            ar &status.iEPBReqLongBrake;    // EPB外部请求长时间驻车反馈（海德为防溜车功能使能反馈）
            ar &status.iEPBReqTempBrake;    // EPB外部请求临停反馈（海德预留）
            ar &status.iEmergencyStopState; //急停开关反馈（海德预留）
            ar &status.iHandBrakeState;     //手刹状态反馈（海德预留）
            ar &status.fBrakePedalDynamic;  //制动踏板力度反馈
            ar &status.iLongBrakeAirPress;  //驻车气压反馈（海德预留）
            ar &status.iTempBrakeAirPress;  //临停气压反馈（海德预留）
        }

        template <class Archive>
        void serialize(Archive &ar, PublishData::DriveStatus_HaiDe &status, const unsigned int version)
        {
            ar &status.iDriveMode;           //驾驶模式反馈
            ar &status.iGearState;           //档位状态反馈
            ar &status.iAccPedalState;       //油门踏板开关反馈（海德预留）
            ar &status.iSeatState;           //司机座位占用反馈（海德预留）
            ar &status.iClearAutoDriveState; //清除自动驾驶模式反馈
            ar &status.fOilValueOpening;     //油门开度反馈
            ar &status.dVehicleSpeed;        //车速反馈
        }

        template <class Archive>
        void serialize(Archive &ar, PublishData::LightStatus_HaiDe &status, const unsigned int version)
        {
            ar &status.iLeftTurnState;    //左转向灯反馈
            ar &status.iRightTurnState;   //右转向灯反馈
            ar &status.iWarningState;     //作业警告灯反馈（海德预留）
            ar &status.iSmallLightState;  //小灯(示廊灯)反馈（海德为示廓灯）
            ar &status.iBigLightState;    //大灯反馈（海德预留）
            ar &status.iBrakeLightState;  //刹车灯反馈
            ar &status.iFogLightState;    //雾灯反馈（海德预留）
            ar &status.iHornState;        //喇叭开关指示灯反馈（海德预留）
            ar &status.iWiperState;       //雨刷状态指示灯反馈（海德预留）
            ar &status.iDetergentState;   //洗涤剂状态指示灯反馈（海德预留）
            ar &status.iNearLightState;   //近光灯反馈
            ar &status.iFarLightState;    //远光灯反馈
            ar &status.iBothFlashState;   //双闪灯反馈（海德预留）
            ar &status.iBackLightState;   //倒车灯反馈
            ar &status.iFrontDoorState;   //前面灯反馈（海德预留）
            ar &status.iMidDoorState;     //中门灯反馈（海德预留）
            ar &status.iSensorPowerState; //传感器电源开关反馈（海德预留）
            ar &status.iBatteryFault;     //电池故障等级反馈（海德预留）
            ar &status.iBatteryState;     //电池状态反馈（海德预留）
            ar &status.fBatteryRemaining; //电池剩余电量反馈（海德为State of charge充电状态）
            ar &status.fOdometer;         //已行驶里程反馈（海德预留）
        }

        template <class Archive>
        void serialize(Archive &ar, PublishData::SweepFunStatus_HaiDe &status, const unsigned int version)
        {
            ar &status.iRubbishBinLift;        //垃圾桶提升请求反馈
            ar &status.iRubbishBinReturn;      //垃圾桶回位请求反馈
            ar &status.iSweepBrushLift;        //扫盘提升反馈（海德预留）
            ar &status.iSweepBrushOpen;        //扫盘开闭反馈（海德预留）
            ar &status.iSweepBrushMode;        //扫盘清扫模式反馈（海德为工作模式反馈）
            ar &status.iUploadWorkState;       //上装工作使能反馈
            ar &status.iSweepBrushRotateState; //扫盘旋转使能反馈（海德预留）
            ar &status.iSprayWaterState;       //喷水使能反馈（海德预留）
            ar &status.iShakeState;            //震打使能反馈（海德预留）
            ar &status.iFanState;              //风机使能反馈（海德预留）
            ar &status.fSweepBrushRotateSpeed; //扫刷旋转快慢速度反馈（海德预留）
            ar &status.fSprayWaterYield;       //喷水量大小反馈（海德预留）
            ar &status.fFanFrequency;          //风机频率大小反馈
        }

        template <class Archive>
        void serialize(Archive &ar, PublishData::ControllerStatus_HaiDe &status, const unsigned int version)
        {
            ar &status.iDCDC12VState;     // DCDC12V故障状态反馈（海德预留）
            ar &status.iDCDC24VState;     // DCDC24V故障状态反馈（海德预留）
            ar &status.iFanWorkState;     //风机工作状态反馈（海德预留）
            ar &status.iOilPumpWorkState; //油泵工作状态反馈（海德预留）
            ar &status.iMotorFaultCode;   //风机/油泵电机故障码反馈（海德预留）
            ar &status.iBMSFaultCode;     // BMS故障码反馈（海德预留）
            ar &status.iOilRotateSpeed;   //油泵实际转速反馈
            ar &status.iVCUVersionH;      // VCU版本号高位
            ar &status.iVCUVersionL;      // VCU版本号低位
        }

        /* ControlCmd_HaiDe */
        template <class Archive>
        void serialize(Archive &ar, PublishData::ControlCmd_HaiDe &cmd, const unsigned int version)
        {
            ar &cmd.stBrakeCmd;
            ar &cmd.stDriveCmd;
            ar &cmd.stLightCmd;
            ar &cmd.stSweepFunCmd;
            ar &cmd.stTurnCmd;
            ar &cmd.status;
            ar &cmd.reason;
        }

        /* VehicleStatus_HaiDe */
        template <class Archive>
        void serialize(Archive &ar, PublishData::VehicleStatus_HaiDe &car_status, const unsigned int version)
        {
            ar &car_status.stCtrlStatus;     // 刹车反馈
            ar &car_status.stTurnStatus;     // 车速反馈
            ar &car_status.stBrakeStatus;    // 油门反馈
            ar &car_status.stDriveStatus;    // 转向指令反馈
            ar &car_status.stLightStatus;    // 转向角速度反馈
            ar &car_status.stSweepFunStatus; // 风机频率反馈
        }

    }
}

#endif // CONTROL_HAIDE_H
