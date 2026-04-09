#ifndef SWEEPERPERCEPTION_FILEUTIL_HPP
#define SWEEPERPERCEPTION_FILEUTIL_HPP

#include <dirent.h>
#include <future>
#include <map>
#include <vector>
#include <opencv2/opencv.hpp>
#include <algorithm>
#include <pcl/point_types.h>
#include <pcl/point_cloud.h>
#include "include/MSFLPublish.h"
#include "msfl_msgs/msg/msfl_total_out.hpp"
#include "Config.h"

using namespace PublishData;
using namespace std;

static std::map<int,std::string> cameraid2name {
    {0,"center_left"},
    {1,"center_front"},
    {2,"center_right"},
    {3,"surrounding_left"},
    {4,"surrounding_front"},
    {5,"surrounding_right"},
    {6,"surrounding_back"}
};

static std::map<int,std::string> lidarid2name {
    {0,"top_front"},
    {1,"left_front"},
    {2,"right_front"},
    {3,"right_back"},
    {4,"left_back"}
};

template<typename T>
static int loadData(const char *file, T **data, unsigned int *length) {
    std::fstream dataFile(file, std::ifstream::in);

    if (!dataFile.is_open()) {
        std::cout << "Can't open files: " << file << std::endl;
        return -1;
    }

    //get length of file:
    unsigned int len = 0;
    dataFile.seekg(0, dataFile.end);
    len = dataFile.tellg();
    dataFile.seekg(0, dataFile.beg);

    //allocate memory:
    char *buffer = new char[len];
    if (buffer == nullptr) {
        std::cout << "Can't malloc buffer." << std::endl;
        dataFile.close();
        exit(-1);
    }

    //read data as a block:
    dataFile.read(buffer, len);
    dataFile.close();

    *data = (T *) buffer;
    *length = len / sizeof(T);
    return 0;
}

static pcl::PointCloud<pcl::PointXYZI>::Ptr bin2XYZICloud(const std::string& path_lidar, float **data, unsigned int *length) {
    loadData<float>(path_lidar.c_str(), data, length);
    pcl::PointCloud<pcl::PointXYZI>::Ptr points_pcl(new pcl::PointCloud<pcl::PointXYZI>);
    for (int idx = 0; idx < *length; idx += 4) {
        pcl::PointXYZI point;
        point.x = (*data)[idx];
        point.y = (*data)[idx + 1];
        point.z = (*data)[idx + 2];
        point.intensity = (*data)[idx + 3];
        points_pcl->points.push_back(point);
    }
    points_pcl->width = points_pcl->points.size();
    points_pcl->height = 1;
    return points_pcl;
}

//static vector<MSFLoutput>
//msfLoutputSParsing(const std::vector<std::string> &msfl_path, int frame, double &splice_angle, int num = 30) {
//    vector<MSFLoutput> msfl_outputs;
//    assert(msfl_path.size() > 0);
//    static int file_i = 0;
//    static ifstream infile(msfl_path[file_i], ios::in);
//    std::string s;
//    int count = -1;
//    while (msfl_outputs.size() != num) {
//        count++;
//        getline(infile, s);
//        if (s.empty()) {
//            if (count != 0) break;
//            infile.close();
//            file_i++;
//            if (file_i >= msfl_path.size()) break;
//            infile.open(msfl_path[file_i]);
//            getline(infile, s);
//        }
//        MSFLoutput msfl_output;
//        memset(&msfl_output, 0, sizeof(msfl_output));
//        std::vector<std::string> res = splitStr(s, "\t");
//        if (0 == res.size()) continue;
//        int msfl_frame = std::atoi(splitStr(res[0], " ").back().c_str());
//        if (msfl_frame < frame)continue;
//        if (msfl_frame > frame) break;
//
//        std::string timestamp = res[1];
//        msfl_output.timestamp = std::atoll(timestamp.c_str());
//        msfl_output.gpsWeek = std::atoi(res[2].c_str());
//        msfl_output.gpsSec = std::atof(res[3].c_str());
//        msfl_output.lat = std::atof(res[4].c_str());
//        msfl_output.lon = std::atof(res[5].c_str());
//        msfl_output.height = std::atof(res[6].c_str());
//        msfl_output.velEast = std::atof(res[7].c_str());
//        msfl_output.velNorth = std::atof(res[8].c_str());
//        msfl_output.velUp = std::atof(res[9].c_str());
//        msfl_output.pitch = std::atof(res[10].c_str());
//        msfl_output.roll = std::atof(res[11].c_str());
//        msfl_output.yaw = std::atof(res[12].c_str());
//        if(res.size() > 38){
//            msfl_output.fault2 = std::atoi(res[39].c_str());
//            splice_angle = std::atof(res[40].c_str());
//        }else {
//            msfl_output.fault2 = std::atoi(res[35].c_str());
//            splice_angle = std::atof(res[36].c_str());
//        }
//        msfl_outputs.emplace_back(msfl_output);
//    }
//    return msfl_outputs;
//}

static pcl::PointCloud<pcl::PointXYZI>::Ptr getLidarPcl(const string& path_lidar) {
    // load point cloud
    int32_t num = 2000000;
    FILE *stream = fopen(path_lidar.c_str(), "rb");
    float *pfdata = new float[num];
    num = fread(pfdata, sizeof(float), num, stream);
    fclose(stream);

    pcl::PointCloud<pcl::PointXYZI>::Ptr points_pcl(new pcl::PointCloud<pcl::PointXYZI>);
    for (int idx = 0; idx < num; idx += 4) {
        pcl::PointXYZI point;
        point.x = pfdata[idx];
        point.y = pfdata[idx + 1];
        point.z = pfdata[idx + 2];
        point.intensity = pfdata[idx + 3];
        points_pcl->points.push_back(point);
    }
    delete[]pfdata;
    points_pcl->width = points_pcl->points.size();
    points_pcl->height = 1;
    return points_pcl;
}

/**
 * @brief 分割字符串
 * @param str 待分割字符
 * @param key 分割字符
 * @return 分割后的字符
 */
std::vector<std::string> splitStr(const std::string &str, const std::string &key) {
    std::vector<std::string> pathes;
    if (str.empty()) return pathes;
    int pos = str.find(key);
    int oldpos = 0;
    if (pos >= 0) {
        std::string tmp = str.substr(0, pos);
        pathes.push_back(tmp);
    }
    while (1) {
        if (pos < 0) break;
        oldpos = pos;
        int newpos = str.find(key, pos + key.length());
        std::string tmp = str.substr(pos + key.length(), newpos - pos - key.length());
        pathes.push_back(tmp);
        pos = newpos;
    }
    int tmplen = 0;
    if (!pathes.empty()) tmplen = pathes.at(pathes.size() - 1).length();
    if (oldpos + tmplen < str.length() - 1) {
        std::string tmp = str.substr(oldpos + key.length());
        pathes.push_back(tmp);
    }
    return pathes;
}


///< <hardware_id, <frame_id, path> >
std::map<int, map<int, string>> getPathInFolder(vector<int> hardware_id, string root) {
    std::map<int, map<int, string>> pathes_in_frame_in_id; ///< different camera with frame id
    for (auto i : hardware_id) {
        string dir = root + to_string(i);
        std::cout<<"@@@ dir : "<<dir<<std::endl;
        std::vector<cv::String> pathes_in_frame;
        try {
            cv::glob(dir, pathes_in_frame, false);
        } catch (exception e) {
            cout << e.what() << " getPathInFolder failed! >> " << dir << endl;
            return pathes_in_frame_in_id;
        }

        ///< sort by frame id
        sort(pathes_in_frame.begin(), pathes_in_frame.end(), [](string a, string b) {
            vector<string> vec_a = splitStr(a, "/");
            vector<string> vec_b = splitStr(b, "/");
            return stoi(splitStr(vec_a.back(), "_")[0]) < stoi(splitStr(vec_b.back(), "_")[0]);
        });
        map<int, string> frame_pathes;
        for (auto path: pathes_in_frame) {
            int frame = stoi(splitStr(splitStr(path, "/").back(), "_")[0]);
            frame_pathes[frame] = path;
        }
        pathes_in_frame_in_id[i] = frame_pathes;
    }
    return pathes_in_frame_in_id;
}


static std::vector<std::string> getSpecificFiles(const char *basePath, std::string specific_name) {
    std::vector<std::string> result;
    DIR *dir;
    struct dirent *ptr;

    if ((dir = opendir(basePath)) == NULL) {
        std::cout<<std::string(basePath)<<std::endl;
        std::cout << "Failed to open " << specific_name << std::endl;
        return result;
    }

    while ((ptr = readdir(dir)) != NULL) {
        if (strcmp(ptr->d_name, ".") == 0 || strcmp(ptr->d_name, "..") == 0)    ///current dir OR parrent dir
            continue;
        else if (ptr->d_type == 8) {
            std::string filename = std::string(ptr->d_name);
            int aaa =  filename.find(specific_name);
            if (aaa > -1) {
                result.push_back(std::string(basePath) + "/" + filename);
            }
        }
    }
    closedir(dir);
    std::sort(result.begin(), result.end());
    return result;
}

static vector<MSFLoutput>
msfLoutputSParsing(const std::vector<std::string> &msfl_path, int frame, double &splice_angle) {
    vector<MSFLoutput> msfl_outputs(30);
    assert(msfl_path.size() > 0);
    static int file_i = 0;
    ifstream infile(msfl_path[file_i], ios::in);
    std::string s;
    std::vector<std::string> res;
    uint64_t pre_line_pose = 0;
    while (getline(infile, s)) {
        int start_pos = s.find("msfl_info");
        if (start_pos > 0){
            s = s.substr(start_pos, s.size());
            res = splitStr(s, "\t");
            int msfl_frame = std::atoi(splitStr(res[0], " ").back().c_str());
            if  (msfl_frame != frame) continue; 
            if (msfl_frame == frame) break;
            // if (msfl_frame > frame){
            //     infile.seekg(pre_line_pose);
            //     return msfl_outputs;
            // }
        }
        // pre_line_pose = infile.tellg();
    }
    if (s.empty()) return msfl_outputs;
    MSFLoutput msfl_output;
    memset(&msfl_output, 0, sizeof(msfl_output));

    std::string timestamp = res[1];
    msfl_output.timestamp = std::atoll(timestamp.c_str());
    msfl_output.gpsWeek = std::atoi(res[2].c_str());
    msfl_output.gpsSec = std::atof(res[3].c_str());
    msfl_output.lat = std::atof(res[4].c_str());
    msfl_output.lon = std::atof(res[5].c_str());
    msfl_output.height = std::atof(res[6].c_str());
    msfl_output.velEast = std::atof(res[7].c_str());
    msfl_output.velNorth = std::atof(res[8].c_str());
    msfl_output.velUp = std::atof(res[9].c_str());
    msfl_output.pitch = std::atof(res[10].c_str());
    msfl_output.roll = std::atof(res[11].c_str());
    msfl_output.yaw = std::atof(res[12].c_str());
#ifndef PERCEPTION2
    msfl_output.posEast = std::atof(res[13].c_str());
    msfl_output.posNorth = std::atof(res[14].c_str());
    msfl_output.posUp = std::atof(res[15].c_str());
    msfl_output.yawMath = std::atof(res[16].c_str());
#endif
    msfl_output.fault2 = 1;//std::atoi(res[18].c_str());
    splice_angle = std::atof(res[res.size()-2].c_str());
    msfl_outputs[0] = msfl_output;
    return msfl_outputs;
}

static std::vector<std::string> getTimeMatchedFiles(const char* basePath, std::string SpecificName, std::string time_suffix)
{
    std::vector<std::string> files =getSpecificFiles(basePath, SpecificName);
    if(files.size()==1) return files;
    string date = time_suffix.substr(34, 8);
    std::vector<std::string> result;
    int hour_minute = stoi(time_suffix.substr(43, 2)) * 60 + stoi(time_suffix.substr(45, 2));
    for(auto file : files){
        std::string basename = splitStr(file,"/").back();
        int size = basename.size();
        std::string basename_date = basename.substr(size-15, 8);
        int basename_hour_minute = stoi(basename.substr(size-4, 2)) +
                              60 * stoi(basename.substr(size-6, 2));
        int time_diff = hour_minute - basename_hour_minute;
        if((basename_date == date) && time_diff >= 0 && time_diff < 3)
            result.push_back(file);
    }
    return result;
}

static std::vector<int> parsingVaildFrame(const std::vector<std::string> &log_path) {
    std::vector<int> vaild_frames_idx;
    assert(log_path.size() > 0);
    vaild_frames_idx.clear();
    static int file_i = 0;
    ifstream infile(log_path[file_i], ios::in);
    std::string s;
    std::vector<std::string> res;
    while (getline(infile, s)) {
        //read msfl
        int msfl_start_pos = s.find("msfl_info");
        if(msfl_start_pos>0){
            s = s.substr(msfl_start_pos, s.size());
            res = splitStr(s, "\t");
            int msfl_frame = std::atoi(splitStr(res[0], " ").back().c_str());
            vaild_frames_idx.emplace_back(msfl_frame);
        }
    }
    return vaild_frames_idx;

}

static std::map<int,map<unsigned long long,string>> getPathByTimestamp(vector<int> hardware_id,string root,std::map<int,std::string> &id2name){
    std::map<int,map<unsigned long long,string>> paths_by_timestamp;
    for (auto i : hardware_id) {
        string dir = root + id2name[i];
        std::cout<<"@@@ dir : "<<dir<<std::endl;
        std::vector<cv::String> pathes_in_frame;
        cv::glob(dir, pathes_in_frame, false);
        ///< sort by timestamp
        sort(pathes_in_frame.begin(), pathes_in_frame.end(), [](string a, string b) {
            vector<string> vec_a = splitStr(splitStr(splitStr(a, "/").back(),".")[0],"_");
            vector<string> vec_b = splitStr(splitStr(splitStr(b, "/").back(),".")[0],"_");
            return stoull(vec_a.back()) < stoull(vec_b.back());
        });
        map<unsigned long long, string> frame_pathes;
        for (auto path: pathes_in_frame) {
            string file_name = splitStr(splitStr(path, "/").back(),".")[0];
            unsigned long long timestamp = stoull(splitStr(file_name,"_").back());
            timestamp=(timestamp/1)*1;
            frame_pathes[timestamp] = path;
        }
        paths_by_timestamp[i] = frame_pathes;
        frame_pathes.clear();
    }
    cout<<"size:"<<paths_by_timestamp.size()<<endl;
    return paths_by_timestamp;
};

inline unsigned long long get_timestamp_ms(const std_msgs::msg::Header &header)
{
    auto total_nanos = static_cast<uint64_t>(header.stamp.sec) * 1000000000 + header.stamp.nanosec;  
    return total_nanos / 1000000; 
}

msfl_msgs::msg::MSFLTotalOut readMSFL(const std::vector<std::string> msfl_path, int count, const std::string frame_id, bool fix)
{
    double splice_angle = 0;
    auto msfl_output = msfLoutputSParsing(msfl_path, count, splice_angle)[0];
    unsigned long long timestamp;
    if(fix)
        timestamp = msfl_output.timestamp / 100;
    else
        timestamp = msfl_output.timestamp;

    std_msgs::msg::Header header;
    uint64_t sec = timestamp / 1000;  
    uint64_t nsec = (timestamp % 1000) * 1000000;
    
    // 创建ROS 2 Time消息  
    builtin_interfaces::msg::Time ros2_time;  
    ros2_time.sec = sec;  
    ros2_time.nanosec = nsec;  
    header.stamp = ros2_time;
    header.frame_id = std::to_string(count);
    auto msfl_totalout = std::make_unique<msfl_msgs::msg::MSFLTotalOut>(); 
    msfl_totalout->header = header;
    msfl_totalout->msfl_to_plan_out.head = msfl_output.head;
    msfl_totalout->msfl_to_plan_out.timestamp = msfl_output.timestamp;
    msfl_totalout->msfl_to_plan_out.gps_week = msfl_output.gpsWeek;
    msfl_totalout->msfl_to_plan_out.gps_sec = msfl_output.gpsSec;
    msfl_totalout->msfl_to_plan_out.lat = msfl_output.lat;
    msfl_totalout->msfl_to_plan_out.lon = msfl_output.lon;
    msfl_totalout->msfl_to_plan_out.height = msfl_output.height;
    msfl_totalout->msfl_to_plan_out.vel_east = msfl_output.velEast;
    msfl_totalout->msfl_to_plan_out.vel_north = msfl_output.velNorth;
    msfl_totalout->msfl_to_plan_out.vel_up = msfl_output.velUp;
    msfl_totalout->msfl_to_plan_out.pitch = msfl_output.pitch;
    msfl_totalout->msfl_to_plan_out.roll = msfl_output.roll;
    msfl_totalout->msfl_to_plan_out.yaw = msfl_output.yaw;
    msfl_totalout->msfl_to_plan_out.pos_east = msfl_output.posEast;
    msfl_totalout->msfl_to_plan_out.pos_north = msfl_output.posNorth;
    msfl_totalout->msfl_to_plan_out.pos_up = msfl_output.posUp;
    msfl_totalout->msfl_to_plan_out.yaw_math = msfl_output.yawMath;
    msfl_totalout->msfl_to_plan_out.sigma_lat = msfl_output.sigmaLat;
    msfl_totalout->msfl_to_plan_out.sigma_lon = msfl_output.sigmaLon;
    msfl_totalout->msfl_to_plan_out.sigma_height = msfl_output.sigmaHeight;
    msfl_totalout->msfl_to_plan_out.sigma_vel_east = msfl_output.sigmaVelEast;
    msfl_totalout->msfl_to_plan_out.sigma_vel_north = msfl_output.sigmaVelNorth;
    msfl_totalout->msfl_to_plan_out.sigma_vel_up = msfl_output.sigmaVelUp;
    msfl_totalout->msfl_to_plan_out.sigma_pitch = msfl_output.sigmaPitch;
    msfl_totalout->msfl_to_plan_out.sigma_roll = msfl_output.sigmaRoll;
    msfl_totalout->msfl_to_plan_out.sigma_yaw = msfl_output.sigmaYaw;
    msfl_totalout->msfl_to_plan_out.acc_x = msfl_output.accX;
    msfl_totalout->msfl_to_plan_out.acc_y = msfl_output.accY;
    msfl_totalout->msfl_to_plan_out.acc_z = msfl_output.accZ;
    msfl_totalout->msfl_to_plan_out.gyro_x = msfl_output.gyroX;
    msfl_totalout->msfl_to_plan_out.gyro_y = msfl_output.gyroY;
    msfl_totalout->msfl_to_plan_out.gyro_z = msfl_output.gyroZ;
    msfl_totalout->msfl_to_plan_out.nav_state = msfl_output.navState;
    msfl_totalout->msfl_to_plan_out.gps_state = msfl_output.gpsState;
    msfl_totalout->msfl_to_plan_out.new_nav_out_flag = msfl_output.newNavOutFlag;
    msfl_totalout->msfl_to_plan_out.hardware_fault_info = msfl_output.hardwareFaultInfo;
    msfl_totalout->msfl_to_plan_out.input_param_fault_info = msfl_output.inputParamFaultInfo;
    msfl_totalout->msfl_to_plan_out.align_fault_info = msfl_output.alignFaultInfo;
    msfl_totalout->msfl_to_plan_out.sensor_out_lost_info = msfl_output.sensorOutLostInfo;
    msfl_totalout->msfl_to_plan_out.align_state = msfl_output.alignState;
    msfl_totalout->msfl_to_plan_out.fault_2 = msfl_output.fault2;

    return *msfl_totalout;
}

msfl_msgs::msg::MSFLTotalOut readMSFL(MSFLoutput& msfl_output, int count)
{
    unsigned long long timestamp;
    timestamp = msfl_output.timestamp;

    std_msgs::msg::Header header;
    uint64_t sec = timestamp / 1000;  
    uint64_t nsec = (timestamp % 1000) * 1000000;
    
    // 创建ROS 2 Time消息  
    builtin_interfaces::msg::Time ros2_time;  
    ros2_time.sec = sec;  
    ros2_time.nanosec = nsec;  
    header.stamp = ros2_time;
    header.frame_id = std::to_string(count);
    auto msfl_totalout = std::make_unique<msfl_msgs::msg::MSFLTotalOut>(); 
    msfl_totalout->header = header;
    msfl_totalout->msfl_to_plan_out.head = msfl_output.head;
    msfl_totalout->msfl_to_plan_out.timestamp = msfl_output.timestamp;
    msfl_totalout->msfl_to_plan_out.gps_week = msfl_output.gpsWeek;
    msfl_totalout->msfl_to_plan_out.gps_sec = msfl_output.gpsSec;
    msfl_totalout->msfl_to_plan_out.lat = msfl_output.lat;
    msfl_totalout->msfl_to_plan_out.lon = msfl_output.lon;
    msfl_totalout->msfl_to_plan_out.height = msfl_output.height;
    msfl_totalout->msfl_to_plan_out.vel_east = msfl_output.velEast;
    msfl_totalout->msfl_to_plan_out.vel_north = msfl_output.velNorth;
    msfl_totalout->msfl_to_plan_out.vel_up = msfl_output.velUp;
    msfl_totalout->msfl_to_plan_out.pitch = msfl_output.pitch;
    msfl_totalout->msfl_to_plan_out.roll = msfl_output.roll;
    msfl_totalout->msfl_to_plan_out.yaw = msfl_output.yaw;
    msfl_totalout->msfl_to_plan_out.pos_east = msfl_output.posEast;
    msfl_totalout->msfl_to_plan_out.pos_north = msfl_output.posNorth;
    msfl_totalout->msfl_to_plan_out.pos_up = msfl_output.posUp;
    msfl_totalout->msfl_to_plan_out.yaw_math = msfl_output.yawMath;
    msfl_totalout->msfl_to_plan_out.sigma_lat = msfl_output.sigmaLat;
    msfl_totalout->msfl_to_plan_out.sigma_lon = msfl_output.sigmaLon;
    msfl_totalout->msfl_to_plan_out.sigma_height = msfl_output.sigmaHeight;
    msfl_totalout->msfl_to_plan_out.sigma_vel_east = msfl_output.sigmaVelEast;
    msfl_totalout->msfl_to_plan_out.sigma_vel_north = msfl_output.sigmaVelNorth;
    msfl_totalout->msfl_to_plan_out.sigma_vel_up = msfl_output.sigmaVelUp;
    msfl_totalout->msfl_to_plan_out.sigma_pitch = msfl_output.sigmaPitch;
    msfl_totalout->msfl_to_plan_out.sigma_roll = msfl_output.sigmaRoll;
    msfl_totalout->msfl_to_plan_out.sigma_yaw = msfl_output.sigmaYaw;
    msfl_totalout->msfl_to_plan_out.acc_x = msfl_output.accX;
    msfl_totalout->msfl_to_plan_out.acc_y = msfl_output.accY;
    msfl_totalout->msfl_to_plan_out.acc_z = msfl_output.accZ;
    msfl_totalout->msfl_to_plan_out.gyro_x = msfl_output.gyroX;
    msfl_totalout->msfl_to_plan_out.gyro_y = msfl_output.gyroY;
    msfl_totalout->msfl_to_plan_out.gyro_z = msfl_output.gyroZ;
    msfl_totalout->msfl_to_plan_out.nav_state = msfl_output.navState;
    msfl_totalout->msfl_to_plan_out.gps_state = msfl_output.gpsState;
    msfl_totalout->msfl_to_plan_out.new_nav_out_flag = msfl_output.newNavOutFlag;
    msfl_totalout->msfl_to_plan_out.hardware_fault_info = msfl_output.hardwareFaultInfo;
    msfl_totalout->msfl_to_plan_out.input_param_fault_info = msfl_output.inputParamFaultInfo;
    msfl_totalout->msfl_to_plan_out.align_fault_info = msfl_output.alignFaultInfo;
    msfl_totalout->msfl_to_plan_out.sensor_out_lost_info = msfl_output.sensorOutLostInfo;
    msfl_totalout->msfl_to_plan_out.align_state = msfl_output.alignState;
    msfl_totalout->msfl_to_plan_out.fault_2 = msfl_output.fault2;

    return *msfl_totalout;
}

#endif //SWEEPERPERCEPTION_FILEUTIL_HPP
