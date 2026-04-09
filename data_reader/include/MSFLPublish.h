#ifndef MSFLPUBLISH_H
#define MSFLPUBLISH_H

#include <string>
#include <stdint.h>

namespace PublishData
{

//==== 变量类型定义 ====//
//==== MSFL：input  ====//
// INS-D OPVT2A结构体
#if 1
    struct INSD_Data
    {
        double yaw;   // degree, 北偏东为正, [0,    360]
        double pitch; // degree, 向上为正,   [-90,   90]
        double roll;  // degree, 右倾为正,   [-180, 180]

        double gyroX; // degree/s, [-450, 450]
        double gyroY; // degree/s, [-450, 450]
        double gyroZ; // degree/s, [-450, 450]

        double accX; // g, [-8, 8]
        double accY; // g, [-8, 8]
        double accZ; // g, [-8, 8]

        double magn_X; // nT
        double magn_Y;
        double magn_Z;

        float temperature; // 摄氏度
        float Vdd;         // V
        unsigned char USW_L;
        unsigned char USW_H;

        double lat;    // degree
        double lon;    // degree
        double height; // m, elsp height

        double velEast;  // m/s
        double velNorth; // m/s
        double velUp;    // m/s

        double lat_GNSS;    // degree
        double lon_GNSS;    // degree
        double height_GNSS; // m

        double hor_spd; // m/s
        double trk_gnd; // degree, 北偏东为正, [0, 360]
        double ver_spd;

        long long gps_ms;
        char GNSS_info_1;
        char GNSS_info_2;

        char solnSVs;
        unsigned short latency;
        char anglesPosType;
        double heading_GNSS;

        signed short latency_ms_head;
        signed short latency_ms_pos;
        signed short latency_ms_vel;

        float pBar;
        float hBar;
        char newGPS;
        bool isDataValid = false;
    };
#endif

    // INS-D UDD(User Defined Data)结构体
    struct INSD_Data_UDD
    {
        unsigned char pakNum;
        unsigned char dataList[23];

        double gpsINStime; // GPS时间: 周内秒，单位s

        double HeadingAngle; // degree, 北偏东为正, [0, 360]
        double PitchAngle;   // degree, 抬头为正, [-90, 90]
        double RollAngle;    // degree, 右倾为正, [-180, 180]
        double Latitude;     // degree
        double Longitude;    // degree
        double Altitude;     // m
        double VEast;        // m/s
        double VNorth;       // m/s
        double VUP;          // m/s

        double gyroX; // degree/s
        double gyroY; // degree/s
        double gyroZ; // degree/s
        double AccX;  // g
        double AccY;  // g
        double AccZ;  // g

        double gnssLat; // degree
        double gnssLon; // degree
        double gnssAlt; // m
        double Hor_spd; // m/s
        double Trk_gnd; // degree, 北偏东为正, [0, 360]
        double Ver_spd;
        double gnssHeading; // degree
        double gnssPitch;   // degree
        double gnssLatSTD;
        double gnssLonSTD;
        double gnssAltSTD;
        double gnssHeadingSTD;
        double gnssPitchSTD;
        unsigned char GNSS_info_1;
        unsigned char GNSS_info_2;
        unsigned char AnglesPosType;
        unsigned char solnSVs;
        unsigned char NewGPS;
        double gnssPACC;
        double gnssSACC;
        double gdop;
        double pdop;

        unsigned short USW;
        unsigned char insSolnStatus;
        double kfLatSTD;
        double kfLonSTD;
        double kfAltSTD;
        double kfHeadingSTD;

        double odometerDis; // m
        unsigned short NewAidData;

        bool isDataValid = false;
    };

    // BY Output Data
#pragma pack(push, 1)

    struct HEADERBinaryData
    {
        unsigned char head[3];
        unsigned char head_lenth;
        uint16_t msg_id;
        char msg_type;
        unsigned char port_address;
        uint16_t msg_len;
        uint16_t sequence;
        unsigned char idle_time;
        unsigned char time_status;
        uint16_t week;
        int32_t gps_ms;
        uint32_t receiver_status;
        uint16_t reserved;
        uint16_t receiver_sw_version;
    }; // from UG016 P15 table1-6

    struct INSPVAXData
    {
        HEADERBinaryData head;

        uint32_t ins_status;
        uint32_t pos_type;

        double latitude;       // [-90,90]degree
        double longitude;      // [-180,180]degree
        double height;         // height above mean sea level , m
        float undulation;      // m
        double north_velocity; // m/s
        double east_velocity;  // m/s
        double up_velocity;    // m/s
        double roll;           // [-180,180]degree
        double pitch;          // [-90,90]degree
        double azimuth;        // [0, 360]degree, clockwise

        float latitude_deviation;       // std, m
        float longitude_deviation;      //  std, m
        float height_deviation;         // std, m
        float north_velocity_deviation; // std, m/s
        float east_velocity_deviation;  // std, m/s
        float up_velocity_deviation;    // std, m/s
        float roll_deviation;           // std, degree
        float pitch_deviation;          // std, degree
        float azimuth_deviation;        // std, degree
        uint32_t ext_sol_stat;          // 0x00000040: ins solution convergence flag
        uint16_t time_since_update;

        bool updateFlag;
    };

    struct CORRIMUDATAAData
    {
        HEADERBinaryData head;
        unsigned int week;
        double seconds;
        double pitch_rate;       // along x axis, rad/sample; convert: value * frequency
        double roll_rate;        // along y axis, rad/sample; convert: value * frequency
        double yaw_rate;         // along z axis, rad/sample; convert: value * frequency
        double lateral_acc;      // along x axis, (m/s)/sample; convert: value * frequency
        double longitudinal_acc; // along y axis, (m/s)/sample; convert: value * frequency
        double vertical_acc;     // along z axis, (m/s)/sample; convert: value * frequency

        bool isValid = false;
    }; // from UG016 P73

    struct RAWIMUXData
    {
        HEADERBinaryData head;
        unsigned char imuInfo;
        unsigned char imuType;
        unsigned short int week;
        double seconds;
        unsigned int imuStatus;
        int accZ;     // change in velocity count along z axis; covert: value * imu scale factor *frequency
        int accNegY;  // change in velocity count along -Y axis; covert: value * imu scale factor *frequency
        int accX;     // change in velocity count along X axis; covert: value * imu scale factor *frequency
        int gyroZ;    // change in angle count along z axis; covert: value * imu scale factor *frequency
        int gyroNegY; // change in angle count along -Y axis; covert: value * imu scale factor *frequency
        int gyroX;    // change in angle count along x axis; covert: value * imu scale factor *frequency

        bool isValid = false;
    };

    struct StrPP7inputData
    {
        CORRIMUDATAAData corrImuData;
        RAWIMUXData rawIMUdata;
        INSPVAXData inspvaxData;
    };

#pragma pack(pop)

    struct ConvIMUData
    {
        int week;
        double seconds; // s
        double gyroX;   // along x axis, rad/s
        double gyroY;   // along y axis, rad/s
        double gyroZ;   // along z axis, rad/s
        double accX;    // along x axis, m/s^2
        double accY;    // along y axis, m/s^2
        double accZ;    // along z axis, m/s^2
    };

    struct LidarMeasInfo
    {
        char head;     // 为空
        double gpsSec; // unix时间戳
        int gpsWeek;   // 0
        double lat;
        double lon;
        double height;

        double pitchAngle; // degree [-90, 90]
        double rollAngle;  // degree [-180, 180]
        double yawAngle;   // degree [-180, 180]
        float conf;        // 无量纲单位

        bool updateFlag = false;
    };

    struct WSSMeasInfo
    {
        char head;     // 帧头
        double gpsSec; // ss.ms,
        int gpsWeek;   // 0

        long long leftWSSpulseNum;   // signed int;
        long long leftWSSZpulseNum;  // Z pulse nums, signed;
        long long rightWSSpulseNum;  // signed int;
        long long rightWSSZpulseNum; // Z pulse nums, signed int;

        bool updateFlag = false;
    };

    struct DeepCoupledLocateOutPut
    {
        char head; // 帧头
        double timestamp;
        int gpsWeek;
        double gpsSec;
        double lat;      // degree
        double lon;      // degree
        double height;   // m
        double velEast;  // m/s
        double velNorth; // m/s
        double velUp;    // m/s
        double pitch;    // degree, 向上为正, [-90, 90]
        double roll;     // degree, 右倾为正, [-180, 180]
        double yaw;      // degree, 北偏东为正, [0, 360]

        double sigmaLat;      // unit:m
        double sigmaLon;      // unit:m
        double sigmaHeight;   // unit:m
        double sigmaVelEast;  // m/s
        double sigmaVelNorth; // m/s
        double sigmaVelUp;    // m/s
        double sigmaPitch;    // degree
        double sigmaRoll;     // degree
        double sigmaYaw;      // degree
        double bias_gyro_x;
        double bias_gyro_y;
        double bias_gyro_z;
        double bias_acc_x;
        double bias_acc_y;
        double bias_acc_z;
        int state; // 定位状态 -2:数据错误; -1:超出地图范围; 0:未初始化; 1:imu预测; 2:融合lidar; 3:融合轮速仪; 4:融合视觉
        bool updateFlag = false;
    };

    // Observation Integration
    struct MSFLobvInfo
    {
        WSSMeasInfo wssMeasInfo;
        LidarMeasInfo lidarMeasInfo;
        DeepCoupledLocateOutPut lvioInfo;
    };

    //==== MSFL: output ====//
    struct MSFLoutput
    {
        char head; // 帧头
        unsigned long long timestamp;
        int gpsWeek;
        double gpsSec;
        double lat;      // degree
        double lon;      // degree
        double height;   // m
        double velEast;  // m/s
        double velNorth; // m/s
        double velUp;    // m/s
        double pitch;    // degree, 向上为正,   [-90,  90]
        double roll;     // degree, 右倾为正,    [-180, 180]
        double yaw;      // degree, 北偏东为正,   [0,  360]

        double posEast;  // m
        double posNorth; // m
        double posUp;    // m
        double yawMath;  // rad, 东偏北为正,   [-pi,  pi]

        double sigmaLat;      // unit:m
        double sigmaLon;      // unit:m
        double sigmaHeight;   // unit:m
        double sigmaVelEast;  // m/s
        double sigmaVelNorth; // m/s
        double sigmaVelUp;    // m/s
        double sigmaPitch;    // degree
        double sigmaRoll;     // degree
        double sigmaYaw;      // degree

        double accX;  // m/s^2
        double accY;  // m/s^2
        double accZ;  // m/s^2
        double gyroX; // degree/s
        double gyroY; // degree/s
        double gyroZ; // degree/s

        char navState; // 组合导航状态; 0: 初始化; bit0 = 1: INS;  bit1 = 1 : GPS; bit2 = 1 : MC; bit3 = 1 : ODE; bit4 = 1 : Lidar; bit5 = 1 : Camera;
        char gpsState; // GPS状态 	0: SINGLE_POINT；1： DGPS；2： SBAS；3：PPP； 4： RTK_COM；5: RTK_FIX; 6: OTHER;
        bool newNavOutFlag = false;

        char hardwareFaultInfo; // bit0= 1 : config parameter invalid; bit1 = 1, imu; bit2:gps
        char inputParamFaultInfo;
        char alignFaultInfo;
        char sensorOutLostInfo;
        char alignState; // alignState
        char fault2;     // tbd  to be defination
    };

    struct MSFLtoLVIOoutput
    {
        char head; // 帧头
        unsigned long long timestamp;
        int gpsWeek;
        double gpsSec;
        double lat;      // degree
        double lon;      // degree
        double height;   // m
        double velEast;  // m/s
        double velNorth; // m/s
        double velUp;    // m/s
        double pitch;    // degree, 向上为正,   [-90,  90]
        double roll;     // degree, 右倾为正,    [-180, 180
        double yaw;      // degree, 北偏东为正,   [0,  360]

        double sigmaLat;      // unit:m
        double sigmaLon;      // unit:m
        double sigmaHeight;   // unit:m
        double sigmaVelEast;  // m/s
        double sigmaVelNorth; // m/s
        double sigmaVelUp;    // m/s
        double sigmaPitch;    // degree
        double sigmaRoll;     // degree
        double sigmaYaw;      // degree

        double accX;  // m/s^2
        double accY;  // m/s^2
        double accZ;  // m/s^2
        double gyroX; // degree/s
        double gyroY; // degree/s
        double gyroZ; // degree/s

        char navState; // 组合导航状态; 0: 初始化; bit0 = 1: INS;  bit1 = 1 : GPS; bit2 = 1 : MC; bit3 = 1 : ODE; bit4 = 1 : Lidar; bit5 = 1 : Camera;
        char gpsState; // GPS状态 	0: SINGLE_POINT；1： DGPS；2： SBAS；3：PPP； 4： RTK_COM；5: RTK_FIX; 6: OTHER;
        bool newNavOutFlag = false;

        char hardwareFaultInfo; // bit0= 1 : config parameter invalid; bit1 = 1, imu; bit2:gps
        char inputParamFaultInfo;
        char alignFaultInfo;
        char sensorOutLostInfo;
        char alignState; // alignState
        char fault2;     // tbd  to be defination
    };

    struct StrFaultInfo
    {
        char hardwareFaultInfo;   // bit0= 1 : gyro fault; bit1= 1 : acc fault; bit2 = 1 : gnss recv fault;  bit4 = 1 : power too low; bit5 = 1 : power too high; bit6 = 1 : temperature out of operation range
        char inputParamFaultInfo; // bit0 = 1: msfl config param invalid;    bit1 = 1: gyro invalid;   bit2 = 1: acc invalid;
        char alignFaultInfo;
        char sensorOutLostInfo;
    };

    struct MSFLtoLidarOutput
    {
        char head; // 帧头
        unsigned long long timestamp;
        int gpsWeek;
        double gpsSec;
        double lat;      // degree
        double lon;      // degree
        double height;   // m
        double velEast;  // m/s
        double velNorth; // m/s
        double velUp;    // m/s
        double pitch;    // degree, 向上为正,   [-90,  90]
        double roll;     // degree, 右倾为正,    [-180, 180
        double yaw;      // degree, 北偏东为正,   [0,  360]
        double accX;     // m/s^2
        double accY;     // m/s^2
        double accZ;     // m/s^2
        double gyroX;    // degree/s
        double gyroY;    // degree/s
        double gyroZ;    // degree/s

        char navState; // 组合导航状态
        char gpsState; // GPS状态

        char solnState;
        char solnSVs; // 卫星个数
    };

    // MSFL Output Integration
    struct MSFLtotalOut
    {
        MSFLtoLidarOutput msflToLidarOut;
        MSFLtoLVIOoutput msflToLVIOout;
        MSFLoutput msfltoPlanOut;
    };

} // end namespace PublishData

namespace boost
{
    namespace serialization
    {

        template <class Archive>
        void serialize(Archive &ar, PublishData::INSD_Data insd_opvt2a_data, const unsigned int version)
        {
            ar &insd_opvt2a_data.yaw;
            ar &insd_opvt2a_data.pitch;
            ar &insd_opvt2a_data.roll;

            ar &insd_opvt2a_data.gyroX;
            ar &insd_opvt2a_data.gyroY;
            ar &insd_opvt2a_data.gyroZ;

            ar &insd_opvt2a_data.accX;
            ar &insd_opvt2a_data.accY;
            ar &insd_opvt2a_data.accZ;

            ar &insd_opvt2a_data.magn_X;
            ar &insd_opvt2a_data.magn_Y;
            ar &insd_opvt2a_data.magn_Z;

            ar &insd_opvt2a_data.temperature;
            ar &insd_opvt2a_data.Vdd;
            ar &insd_opvt2a_data.USW_L;
            ar &insd_opvt2a_data.USW_H;

            ar &insd_opvt2a_data.lat;
            ar &insd_opvt2a_data.lon;
            ar &insd_opvt2a_data.height;

            ar &insd_opvt2a_data.velEast;
            ar &insd_opvt2a_data.velNorth;
            ar &insd_opvt2a_data.velUp;

            ar &insd_opvt2a_data.lat_GNSS;
            ar &insd_opvt2a_data.lon_GNSS;
            ar &insd_opvt2a_data.height_GNSS;

            ar &insd_opvt2a_data.hor_spd;
            ar &insd_opvt2a_data.trk_gnd;
            ar &insd_opvt2a_data.ver_spd;

            ar &insd_opvt2a_data.gps_ms;
            ar &insd_opvt2a_data.GNSS_info_1;
            ar &insd_opvt2a_data.GNSS_info_2;

            ar &insd_opvt2a_data.solnSVs;
            ar &insd_opvt2a_data.latency;
            ar &insd_opvt2a_data.anglesPosType;
            ar &insd_opvt2a_data.heading_GNSS;

            ar &insd_opvt2a_data.latency_ms_head;
            ar &insd_opvt2a_data.latency_ms_pos;
            ar &insd_opvt2a_data.latency_ms_vel;

            ar &insd_opvt2a_data.pBar;
            ar &insd_opvt2a_data.hBar;
            ar &insd_opvt2a_data.newGPS;
            ar &insd_opvt2a_data.isDataValid;
        };

        template <class Archive>
        void serialize(Archive &ar, PublishData::INSD_Data_UDD insd_udd_data, const unsigned int version)
        {
            ar &insd_udd_data.pakNum;
            ar &insd_udd_data.dataList[23];

            ar &insd_udd_data.gpsINStime;

            ar &insd_udd_data.HeadingAngle;
            ar &insd_udd_data.PitchAngle;
            ar &insd_udd_data.RollAngle;
            ar &insd_udd_data.Latitude;
            ar &insd_udd_data.Longitude;
            ar &insd_udd_data.Altitude;
            ar &insd_udd_data.VEast;
            ar &insd_udd_data.VNorth;
            ar &insd_udd_data.VUP;

            ar &insd_udd_data.gyroX;
            ar &insd_udd_data.gyroY;
            ar &insd_udd_data.gyroZ;
            ar &insd_udd_data.AccX;
            ar &insd_udd_data.AccY;
            ar &insd_udd_data.AccZ;

            ar &insd_udd_data.gnssLat;
            ar &insd_udd_data.gnssLon;
            ar &insd_udd_data.gnssAlt;
            ar &insd_udd_data.Hor_spd;
            ar &insd_udd_data.Trk_gnd;
            ar &insd_udd_data.Ver_spd;
            ar &insd_udd_data.gnssHeading;
            ar &insd_udd_data.gnssPitch;
            ar &insd_udd_data.gnssLatSTD;
            ar &insd_udd_data.gnssLonSTD;
            ar &insd_udd_data.gnssAltSTD;
            ar &insd_udd_data.gnssHeadingSTD;
            ar &insd_udd_data.gnssPitchSTD;
            ar &insd_udd_data.GNSS_info_1;
            ar &insd_udd_data.GNSS_info_2;
            ar &insd_udd_data.AnglesPosType;
            ar &insd_udd_data.solnSVs;
            ar &insd_udd_data.NewGPS;
            ar &insd_udd_data.gnssPACC;
            ar &insd_udd_data.gnssSACC;
            ar &insd_udd_data.gdop;
            ar &insd_udd_data.pdop;

            ar &insd_udd_data.USW;
            ar &insd_udd_data.insSolnStatus;
            ar &insd_udd_data.kfLatSTD;
            ar &insd_udd_data.kfLonSTD;
            ar &insd_udd_data.kfAltSTD;
            ar &insd_udd_data.kfHeadingSTD;

            ar &insd_udd_data.odometerDis;
            ar &insd_udd_data.NewAidData;

            ar &insd_udd_data.isDataValid;
        };

        template <class Archive>
        void serialize(Archive &ar, PublishData::LidarMeasInfo lidar_meas_info, const unsigned int version)
        {
            ar &lidar_meas_info.head;
            ar &lidar_meas_info.gpsSec;
            ar &lidar_meas_info.gpsWeek;
            ar &lidar_meas_info.lat;
            ar &lidar_meas_info.lon;
            ar &lidar_meas_info.height;

            ar &lidar_meas_info.pitchAngle;
            ar &lidar_meas_info.rollAngle;
            ar &lidar_meas_info.yawAngle;
            ar &lidar_meas_info.conf;

            ar &lidar_meas_info.updateFlag;
        };

        template <class Archive>
        void serialize(Archive &ar, PublishData::WSSMeasInfo wss_meas_info, const unsigned int version)
        {
            ar &wss_meas_info.head;
            ar &wss_meas_info.gpsSec;
            ar &wss_meas_info.gpsWeek;

            ar &wss_meas_info.leftWSSpulseNum;
            ar &wss_meas_info.leftWSSZpulseNum;
            ar &wss_meas_info.rightWSSpulseNum;
            ar &wss_meas_info.rightWSSZpulseNum;

            ar &wss_meas_info.updateFlag;
        };

        template <class Archive>
        void serialize(Archive &ar, PublishData::DeepCoupledLocateOutPut dcl_data, const unsigned int version)
        {
            ar &dcl_data.head;
            ar &dcl_data.timestamp;
            ar &dcl_data.gpsWeek;
            ar &dcl_data.gpsSec;
            ar &dcl_data.lat;
            ar &dcl_data.lon;
            ar &dcl_data.height;
            ar &dcl_data.velEast;
            ar &dcl_data.velNorth;
            ar &dcl_data.velUp;
            ar &dcl_data.pitch;
            ar &dcl_data.roll;
            ar &dcl_data.yaw;

            ar &dcl_data.sigmaLat;
            ar &dcl_data.sigmaLon;
            ar &dcl_data.sigmaHeight;
            ar &dcl_data.sigmaVelEast;
            ar &dcl_data.sigmaVelNorth;
            ar &dcl_data.sigmaVelUp;
            ar &dcl_data.sigmaPitch;
            ar &dcl_data.sigmaRoll;
            ar &dcl_data.sigmaYaw;
            ar &dcl_data.bias_gyro_x;
            ar &dcl_data.bias_gyro_y;
            ar &dcl_data.bias_gyro_z;
            ar &dcl_data.bias_acc_x;
            ar &dcl_data.bias_acc_y;
            ar &dcl_data.bias_acc_z;
            ar &dcl_data.state;
            ar &dcl_data.updateFlag;
        };

        template <class Archive>
        void serialize(Archive &ar, PublishData::MSFLobvInfo msfl_obv_info, const unsigned int version)
        {
            ar &msfl_obv_info.wssMeasInfo;
            ar &msfl_obv_info.lidarMeasInfo;
            ar &msfl_obv_info.lvioInfo;
        };

        template <class Archive>
        void serialize(Archive &ar, PublishData::MSFLoutput &msfloutput, const unsigned int version)
        {
            ar &msfloutput.head;
            ar &msfloutput.timestamp;
            ar &msfloutput.gpsWeek;
            ar &msfloutput.gpsSec;
            ar &msfloutput.lat;
            ar &msfloutput.lon;
            ar &msfloutput.height;
            ar &msfloutput.velEast;
            ar &msfloutput.velNorth;
            ar &msfloutput.velUp;
            ar &msfloutput.pitch;
            ar &msfloutput.roll;
            ar &msfloutput.yaw;

            ar &msfloutput.posEast;
            ar &msfloutput.posNorth;
            ar &msfloutput.posUp;
            ar &msfloutput.yawMath;

            ar &msfloutput.sigmaLat;
            ar &msfloutput.sigmaLon;
            ar &msfloutput.sigmaHeight;
            ar &msfloutput.sigmaVelEast;
            ar &msfloutput.sigmaVelNorth;
            ar &msfloutput.sigmaVelUp;
            ar &msfloutput.sigmaPitch;
            ar &msfloutput.sigmaRoll;
            ar &msfloutput.sigmaYaw;

            ar &msfloutput.accX;
            ar &msfloutput.accY;
            ar &msfloutput.accZ;
            ar &msfloutput.gyroX;
            ar &msfloutput.gyroY;
            ar &msfloutput.gyroZ;

            ar &msfloutput.navState;
            ar &msfloutput.gpsState;

            ar &msfloutput.newNavOutFlag;

            ar &msfloutput.hardwareFaultInfo;
            ar &msfloutput.inputParamFaultInfo;
            ar &msfloutput.alignFaultInfo;
            ar &msfloutput.sensorOutLostInfo;
            ar &msfloutput.alignState;
            ar &msfloutput.fault2;
        };

        template <class Archive>
        void serialize(Archive &ar, PublishData::MSFLtoLVIOoutput msfltolvioutput, const unsigned int version)
        {
            ar &msfltolvioutput.head;
            ar &msfltolvioutput.timestamp;
            ar &msfltolvioutput.gpsWeek;
            ar &msfltolvioutput.gpsSec;
            ar &msfltolvioutput.lat;
            ar &msfltolvioutput.lon;
            ar &msfltolvioutput.height;
            ar &msfltolvioutput.velEast;
            ar &msfltolvioutput.velNorth;
            ar &msfltolvioutput.velUp;
            ar &msfltolvioutput.pitch;
            ar &msfltolvioutput.roll;
            ar &msfltolvioutput.yaw;

            ar &msfltolvioutput.sigmaLat;
            ar &msfltolvioutput.sigmaLon;
            ar &msfltolvioutput.sigmaHeight;
            ar &msfltolvioutput.sigmaVelEast;
            ar &msfltolvioutput.sigmaVelNorth;
            ar &msfltolvioutput.sigmaVelUp;
            ar &msfltolvioutput.sigmaPitch;
            ar &msfltolvioutput.sigmaRoll;
            ar &msfltolvioutput.sigmaYaw;

            ar &msfltolvioutput.accX;
            ar &msfltolvioutput.accY;
            ar &msfltolvioutput.accZ;
            ar &msfltolvioutput.gyroX;
            ar &msfltolvioutput.gyroY;
            ar &msfltolvioutput.gyroZ;

            ar &msfltolvioutput.navState;
            ar &msfltolvioutput.gpsState;

            ar &msfltolvioutput.newNavOutFlag;

            ar &msfltolvioutput.hardwareFaultInfo;
            ar &msfltolvioutput.inputParamFaultInfo;
            ar &msfltolvioutput.alignFaultInfo;
            ar &msfltolvioutput.sensorOutLostInfo;
            ar &msfltolvioutput.alignState;
            ar &msfltolvioutput.fault2;
        };

        template <class Archive>
        void serialize(Archive &ar, PublishData::StrFaultInfo strfaultinfo, const unsigned int version)
        {
            ar &strfaultinfo.hardwareFaultInfo;
            ar &strfaultinfo.inputParamFaultInfo;
            ar &strfaultinfo.alignFaultInfo;
            ar &strfaultinfo.sensorOutLostInfo;
        };

        template <class Archive>
        void serialize(Archive &ar, PublishData::MSFLtoLidarOutput msfltolidaroutput, const unsigned int version)
        {
            ar &msfltolidaroutput.head;
            ar &msfltolidaroutput.timestamp;
            ar &msfltolidaroutput.gpsWeek;
            ar &msfltolidaroutput.gpsSec;
            ar &msfltolidaroutput.lat;
            ar &msfltolidaroutput.lon;
            ar &msfltolidaroutput.height;
            ar &msfltolidaroutput.velEast;
            ar &msfltolidaroutput.velNorth;
            ar &msfltolidaroutput.velUp;
            ar &msfltolidaroutput.pitch;
            ar &msfltolidaroutput.roll;
            ar &msfltolidaroutput.yaw;
            ar &msfltolidaroutput.accX;
            ar &msfltolidaroutput.accY;
            ar &msfltolidaroutput.accZ;
            ar &msfltolidaroutput.gyroX;
            ar &msfltolidaroutput.gyroY;
            ar &msfltolidaroutput.gyroZ;

            ar &msfltolidaroutput.navState;
            ar &msfltolidaroutput.gpsState;

            ar &msfltolidaroutput.solnState;
            ar &msfltolidaroutput.solnSVs;
        };

        template <class Archive>
        void serialize(Archive &ar, PublishData::MSFLtotalOut msfltotalout, const unsigned int version)
        {
            ar &msfltotalout.msflToLidarOut;
            ar &msfltotalout.msflToLVIOout;
            ar &msfltotalout.msfltoPlanOut;
        };

    } // end namespace boost

} // end namespace serialization

#endif // MSFLPUBLISH_H
