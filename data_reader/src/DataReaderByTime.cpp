#include <fstream>  
#include <iostream>  
#include <memory>  
#include <vector>  
#include <condition_variable>  
#include <mutex>  
#include <queue>
#include "FileUtil.hpp"

#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/image.hpp"  
#include "cv_bridge/cv_bridge.hpp"
#include "sensor_msgs/msg/point_cloud2.hpp"  
#include "sensor_msgs/point_cloud2_iterator.hpp"  
#include <pcl_conversions/pcl_conversions.h>
#include "msfl_msgs/msg/msfl_total_out.hpp"
#include "custom/BaseRead.hpp"
#include "custom/SelectReader.hpp"
#include "include/PerceptionPublish.h"
#include "include/nlohmann/json.hpp"
#include "perception_msgs/msg/perception_output.hpp"

using namespace std;
typedef PublishData::PerceptionRecord DataStruct;


struct FrameIndex {
    int start;
    int end;
};

class DataReaderByTimestampNode : public rclcpp::Node {  
public:  
    DataReaderByTimestampNode() : Node("data_reader_node") 
    {   
        params_declare();
        start_frame = this->get_parameter("start_frame").as_int();
        start_timestamp =  this->get_parameter("start_timestamp").as_int();
        data_path = this->get_parameter("data_path").as_string();
        freq = this->get_parameter("freq").as_int();
        single_mode = this->get_parameter("single_mode").as_bool();
        play_type = this->get_parameter("play_type").as_int();
        append_channels = this->get_parameter("append_channels").as_bool();
        display_camera_index = this->get_parameter("display_camera_index").as_int(); // 添加这一行
        custom_data_dir = data_path + "/perception/struct_data";
        if (play_type == 1) {
            file_list = getSpecificFiles(custom_data_dir.c_str(), "TrashDetection_PerceptionRecord");
        } else if (play_type == 2) {
            file_list = getSpecificFiles(data_path.c_str(), ".jpg");
            cam_pubs.resize(8);
            for (auto id:camera_index) {
                cam_pubs[id]=this->create_publisher<sensor_msgs::msg::Image>("/"+cameraid2name[id]+"/rgb/image_raw",5);
            }

            msfl_pub  = this->create_publisher<msfl_msgs::msg::MSFLTotalOut>("/msfl/msfltotalout", 5);
            timer_ = this->create_wall_timer(std::chrono::milliseconds(freq), std::bind(&DataReaderByTimestampNode::timer_callback, this));
            for (int i = 0; i < file_list.size(); i++) {
                valid_frame_index.push_back(i); 
            }
            index_it = valid_frame_index.begin();

            return;
        } else if (play_type == 3) { 
            file_list = getCocoTestImages(data_path.c_str(), ids);
            cam_pubs.resize(8);
            for (auto id:camera_index) {
                cam_pubs[id]=this->create_publisher<sensor_msgs::msg::Image>("/"+cameraid2name[id]+"/rgb/image_raw",5);
            }

            msfl_pub  = this->create_publisher<msfl_msgs::msg::MSFLTotalOut>("/msfl/msfltotalout", 5);
            timer_ = this->create_wall_timer(std::chrono::milliseconds(freq), std::bind(&DataReaderByTimestampNode::timer_callback, this));
            for (int i = 0; i < file_list.size(); i++) {
                valid_frame_index.push_back(i); 
            }
            index_it = valid_frame_index.begin();

            return;
        } else if (play_type == 4) { 
            file_list = getCocoTestPoints(data_path.c_str(), ids);
            lidar_pubs.resize(5);
            for(auto id:lidar_index){
                lidar_pubs[id]=this->create_publisher<sensor_msgs::msg::PointCloud2>("/"+lidarid2name[id]+"/lidar_points",5);
            }

            msfl_pub  = this->create_publisher<msfl_msgs::msg::MSFLTotalOut>("/msfl/msfltotalout", 5);
            timer_ = this->create_wall_timer(std::chrono::milliseconds(freq), std::bind(&DataReaderByTimestampNode::timer_callback, this));
            for (int i = 0; i < file_list.size(); i++) {
                valid_frame_index.push_back(i); 
            }
            index_it = valid_frame_index.begin();

            return;            
        } else {
            file_list = getSpecificFiles(custom_data_dir.c_str(), "MultiFusion_PerceptionRecord");
        }

        std::cout << "custom_data_dir:" << custom_data_dir << std::endl;
        int index_tmp = 0;
        for (int i = 0; i < file_list.size(); i++) {
            final_track_box_reader_list.push_back(new SelectReader<DataStruct>(file_list[i], valid_frame_index));
            FrameIndex fi;
            fi.start = index_tmp;
            fi.end = valid_frame_index[valid_frame_index.size()-1];
            frame_index_list.push_back(fi);
            index_tmp = valid_frame_index[valid_frame_index.size()-1] + 1;
            std::cout << "[" << fi.start << "->" << fi.end << "] " << file_list[i] << std::endl;
        }

        index_it = valid_frame_index.begin();
        if(single_mode){
            single_index = std::find(valid_frame_index.begin(),valid_frame_index.end(),start_frame);
            if(single_index == valid_frame_index.end()){
                std::cerr<<"no valid frame"<<std::endl;
            }
        }

        std::string config_path = data_path + "/perception/data/PerceptionCfg_PC.yaml";
        std::string vehicle_info_path = data_path + "/perception/data/vehicle_info.json";
        perception::base::ConfigParam::setConfig(config_path, "", "", vehicle_info_path);

        camera_index.clear();
        for (int i = 0; i < perception::base::ConfigParam::camera_topic.size(); i++) {
            camera_index.push_back(i);
        }

        lidar_index.clear();
        for (int i = 0; i < perception::base::ConfigParam::lidar_index.size(); i++) {
            lidar_index.push_back(perception::base::ConfigParam::lidar_index[i]);
        }

        for (int i = 0; i < perception::base::ConfigParam::camera_topic.size(); i++) {
            cameraid2name[i] = splitStr(perception::base::ConfigParam::camera_topic[i], "/")[1];
        }

        for (int i = 0; i < perception::base::ConfigParam::lidar_topic.size(); i++) {
            lidarid2name[i] = splitStr(perception::base::ConfigParam::lidar_topic[i], "/")[1];
        }

        img_pathes_in_timestamp = getPathByTimestamp(camera_index, data_path+"/perception/record/jpeg/",cameraid2name);
        lidar_pathes_in_timestamp = getPathByTimestamp(lidar_index, data_path+"/perception/record/bin/",lidarid2name);
        cam_pubs.resize(cameraid2name.size());
        lidar_pubs.resize(lidarid2name.size());
        for (auto id:camera_index)
        {
            /* code */
            cam_pubs[id]=this->create_publisher<sensor_msgs::msg::Image>("/"+cameraid2name[id]+"/rgb/image_raw",5);
        }

        for(auto id:lidar_index){
            lidar_pubs[id]=this->create_publisher<sensor_msgs::msg::PointCloud2>("/"+lidarid2name[id]+"/lidar_points",5);
            // lidar_pubs.push_back(this->create_publisher<sensor_msgs::msg::PointCloud2>("/rslidar_points",5));
        }

        msfl_pub  = this->create_publisher<msfl_msgs::msg::MSFLTotalOut>("/msfl/msfltotalout", 5);
  
        // 设置定时器来周期性地读取和发布数据
        timer_ = this->create_wall_timer(std::chrono::milliseconds(freq), std::bind(&DataReaderByTimestampNode::timer_callback, this)); 
    }

private:
    std::vector<std::string> getCocoTestImages(std::string jsonPath, std::vector<int>& ids) {
        std::vector<std::string> result;
        std::ifstream input_file(jsonPath); // 替换为你的 JSON 文件路径
        if (!input_file.is_open()) {
            std::cerr << "Failed to open JSON file!" << std::endl;
        }

        nlohmann::json j;
        try {
            input_file >> j; // 从文件流解析 JSON
            for (const auto &area : j["images"]) {
                int id = int(area["id"]);
                std::string  file_path = jsonPath.substr(0, jsonPath.find_last_of("/")) +"/"+ string(area["file_name"]);
                // cout << id << ", " << file_path << std::endl;
                result.push_back(file_path);
                ids.push_back(id);
            }
            input_file.close();        
        }
        catch (const nlohmann::json::parse_error &e) {
            std::cerr << "JSON parse error: " << e.what() << std::endl;
        }
        
        return result;
    }

    std::vector<std::string> getCocoTestPoints(std::string jsonPath, std::vector<int>& ids) {
        std::vector<std::string> result;
        std::ifstream input_file(jsonPath); // 替换为你的 JSON 文件路径
        if (!input_file.is_open()) {
            std::cerr << "Failed to open JSON file!" << std::endl;
        }

        nlohmann::json j;
        try {
            input_file >> j; // 从文件流解析 JSON
            for (const auto &area : j["images"]) {
                int id = int(area["id"]);
                std::string  file_path = jsonPath.substr(0, jsonPath.find_last_of("/")) +"/"+ string(area["file_name"]);
                // cout << id << ", " << file_path << std::endl;
                result.push_back(file_path);
                ids.push_back(id);
            }
            input_file.close();        
        }
        catch (const nlohmann::json::parse_error &e) {
            std::cerr << "JSON parse error: " << e.what() << std::endl;
        }
        
        return result;
    }

    sensor_msgs::msg::Image::SharedPtr readImage(int camera_id,unsigned long long timestamp){
        cv::Mat image;
        // std::cout<<" camera_id: "<<camera_id << ", size: [" << perception::base::ConfigParam::image_shapes[camera_id][0] << "," << perception::base::ConfigParam::image_shapes[camera_id][1] << "]" << std::endl;
        sensor_msgs::msg::Image::SharedPtr ros_image; 
        if (img_pathes_in_timestamp.count(camera_id) != 0 ){
            if(img_pathes_in_timestamp[camera_id].count(timestamp)!=0){
                string image_path = img_pathes_in_timestamp[camera_id][timestamp];
                std::cout<<"camera_id: "<<camera_id<<", image path: "<<image_path<< ", size: [" << perception::base::ConfigParam::image_shapes[camera_id][0] << "," << perception::base::ConfigParam::image_shapes[camera_id][1] << "]" << std::endl;
                image = cv::imread(image_path);
                cv::resize(image,image,cv::Size(perception::base::ConfigParam::image_shapes[camera_id][0], perception::base::ConfigParam::image_shapes[camera_id][1]));    ///<模拟实际输入
                std_msgs::msg::Header header;
                uint64_t sec = timestamp / 1000;  
                uint64_t nsec = (timestamp % 1000) * 1000000;
                builtin_interfaces::msg::Time ros2_time;  
                ros2_time.sec = sec;  
                ros2_time.nanosec = nsec;  
                header.stamp = ros2_time; 
                header.frame_id = std::to_string(*index_it);
                cv_bridge::CvImage cv_image(header, sensor_msgs::image_encodings::BGR8, image);  
                ros_image = cv_image.toImageMsg();
            }else{
                cout << "camera id: "<<camera_id<<", no camera timestamp: "<<timestamp<<" in timestamp"<<endl;
            }
        }else{
            cout << "no camera id: "<<camera_id<<"in camera"<<endl;
        }
        return ros_image;
    }

    sensor_msgs::msg::Image::SharedPtr readImage(std::string& image_path,unsigned long long timestamp){
        sensor_msgs::msg::Image::SharedPtr ros_image; 
        cv::Mat image = cv::imread(image_path);
        cv::resize(image,image,cv::Size(1920,1080));    ///<模拟实际输入
        std_msgs::msg::Header header;
        uint64_t sec = timestamp / 1000;  
        uint64_t nsec = (timestamp % 1000) * 1000000;
        builtin_interfaces::msg::Time ros2_time;  
        ros2_time.sec = sec;  
        ros2_time.nanosec = nsec;  
        header.stamp = ros2_time; 
        header.frame_id = std::to_string(*index_it);
        cv_bridge::CvImage cv_image(header, sensor_msgs::image_encodings::BGR8, image);  
        ros_image = cv_image.toImageMsg();

        return ros_image;
    }

    sensor_msgs::msg::PointCloud2 readLidar(int lidar_id, unsigned long long timestamp){
        sensor_msgs::msg::PointCloud2 point_cloud_msg;
        if (lidar_pathes_in_timestamp.count(lidar_id) != 0 ){
            if(lidar_pathes_in_timestamp[lidar_id].count(timestamp)!=0){
                string bin_path = lidar_pathes_in_timestamp[lidar_id][timestamp];
                
                std_msgs::msg::Header header;
                uint64_t sec = timestamp / 1000;  
                uint64_t nsec = (timestamp % 1000) * 1000000; 
                builtin_interfaces::msg::Time ros2_time;  
                ros2_time.sec = sec;  
                ros2_time.nanosec = nsec;  
                header.stamp = ros2_time;
                header.frame_id = std::to_string(*index_it);
                
                auto point_cloud = getLidarPcl(bin_path);
                
                pcl::toROSMsg(*point_cloud,point_cloud_msg); 
                point_cloud_msg.header=header;
                
            }else{
                cout << "lidar id:"<<lidar_id<<", no lidar timestamp :"<<timestamp<<" in timestamp"<<endl;
            }
        }else{
            cout << "no lidar id:"<<lidar_id<<"in lidar"<<endl;
        }
        return point_cloud_msg;
    }

    sensor_msgs::msg::PointCloud2 readLidar(std::string& lidar_path,unsigned long long timestamp){
        sensor_msgs::msg::PointCloud2 point_cloud_msg;
        std_msgs::msg::Header header;
        uint64_t sec = timestamp / 1000;  
        uint64_t nsec = (timestamp % 1000) * 1000000; 
        builtin_interfaces::msg::Time ros2_time;  
        ros2_time.sec = sec;  
        ros2_time.nanosec = nsec;  
        header.stamp = ros2_time;
        header.frame_id = std::to_string(*index_it);
        
        auto point_cloud = getLidarPcl(lidar_path);
        
        pcl::toROSMsg(*point_cloud,point_cloud_msg); 
        point_cloud_msg.header=header;

        return point_cloud_msg;
    }

    void timer_callback()
    {
        if (play_type == 2 || play_type == 3) { 
            sync_play_flag_ = this->get_parameter("sync_play").as_bool();
            if(index_it ==valid_frame_index.end()){
                RCLCPP_INFO(this->get_logger(), "================= reader end ========================\n");
                return;
            }

            RCLCPP_INFO(this->get_logger(), "================= start ====================== frame_num = %d", *index_it);
            cv::Mat img;
            // std::cout<<"cam id: "<<index<<"  timestamp: "<<record_data.images_timer[index]<<std::endl;
            unsigned long long timestamp = (ids.size() != 0) ? ids[(*index_it)] : (*index_it);
            auto camera_msg = readImage(file_list[(*index_it)], timestamp);
            for (auto index:camera_index) {
                if(camera_msg!=nullptr){
                    cam_pubs[index]->publish(*camera_msg);
                    RCLCPP_INFO(this->get_logger(), "camera index:%d, file:%s, timestamp:%lld", index, file_list[(*index_it)].c_str(),get_timestamp_ms(camera_msg->header));  
                }
            }
            if(camera_msg != nullptr){
                cv_bridge::CvImagePtr cv_ptr = cv_bridge::toCvCopy(camera_msg, sensor_msgs::image_encodings::TYPE_8UC3);
                cv::resize(cv_ptr->image, img, cv::Size(608, 608));
            }
            msfl_msgs::msg::MSFLTotalOut msfl_msg;
            std_msgs::msg::Header header;
            uint64_t sec = timestamp / 1000;  
            uint64_t nsec = (timestamp % 1000) * 1000000;
            
            // 创建ROS 2 Time消息  
            builtin_interfaces::msg::Time ros2_time;  
            ros2_time.sec = sec;  
            ros2_time.nanosec = nsec;  
            header.stamp = ros2_time;
            header.frame_id = std::to_string((*index_it));
            msfl_msg.header = header;
            msfl_msg.msfl_to_plan_out.timestamp = timestamp;

            msfl_pub->publish(msfl_msg);
            RCLCPP_INFO(this->get_logger(), "msfl   id:%s, timestamp: %lld",msfl_msg.header.frame_id.c_str(), get_timestamp_ms(msfl_msg.header));

            index_it++;
            RCLCPP_INFO(this->get_logger(), "================= end ======================== \n");
            
            if(sync_play_flag_){
                if(img.empty()) img = cv::Mat(608,608, CV_8UC3, cv::Scalar(0,0,0));
                cv::imshow("sync_front_center_img", img);
                if(sync_character_=='q'){
                    sync_character_ = cv::waitKey(0);
                }else{
                    sync_character_ = cv::waitKey(1);
                }
            }
            return;
        } else if (play_type == 4) { 
            sync_play_flag_ = this->get_parameter("sync_play").as_bool();
            if(index_it ==valid_frame_index.end()){
                RCLCPP_INFO(this->get_logger(), "================= reader end ========================\n");
                return;
            }

            RCLCPP_INFO(this->get_logger(), "================= start ====================== frame_num = %d", *index_it);
            unsigned long long timestamp = (ids.size() != 0) ? ids[(*index_it)] : (*index_it);
            for (auto index:lidar_index)
            {
                auto lidar_msg = readLidar(file_list[(*index_it)], timestamp);
                if(lidar_msg.height>0){
                    lidar_pubs[index]->publish(lidar_msg);
                    RCLCPP_INFO(this->get_logger(), "lidar index:%d id:%s, timestamp: %lld",index, lidar_msg.header.frame_id.c_str(),get_timestamp_ms(lidar_msg.header));  
                }
            }

            msfl_msgs::msg::MSFLTotalOut msfl_msg;
            std_msgs::msg::Header header;
            uint64_t sec = timestamp / 1000;  
            uint64_t nsec = (timestamp % 1000) * 1000000;
            
            // 创建ROS 2 Time消息  
            builtin_interfaces::msg::Time ros2_time;  
            ros2_time.sec = sec;  
            ros2_time.nanosec = nsec;  
            header.stamp = ros2_time;
            header.frame_id = std::to_string((*index_it));
            msfl_msg.header = header;
            msfl_msg.msfl_to_plan_out.timestamp = timestamp;

            msfl_pub->publish(msfl_msg);
            RCLCPP_INFO(this->get_logger(), "msfl   id:%s, timestamp: %lld",msfl_msg.header.frame_id.c_str(), get_timestamp_ms(msfl_msg.header));

            index_it++;
            RCLCPP_INFO(this->get_logger(), "================= end ======================== \n");
            
            if(sync_play_flag_){
                // if(sync_character_=='q'){
                //     sync_character_ = 0;
                // }else{
                //     sync_character_ = 1;
                // }
            }
            return;
        }

        sync_play_flag_ = this->get_parameter("sync_play").as_bool();

        if(index_it ==valid_frame_index.end()){
            index_it = valid_frame_index.begin();
        }
        if(index_it!=valid_frame_index.end()){
            if (*index_it < start_frame) {
                while (*index_it < start_frame) {
                    index_it++;
                }
            }

            if(single_mode){
                index_it = single_index;
            }

            RCLCPP_INFO(this->get_logger(), "================= start ====================== frame_num = %d", *index_it);

            int hit_index = -1;
            for (int j = 0; j < frame_index_list.size(); j++) {
                if ((*index_it) >= frame_index_list[j].start && (*index_it) <= frame_index_list[j].end) {
                    hit_index = j;
                    break;
                }
            }

            DataStruct record_data;
            if (hit_index != -1) {
                final_track_box_reader_list[hit_index]->readFrame((*index_it)-frame_index_list[hit_index].start);
                record_data =final_track_box_reader_list[hit_index]->data;
            } else {
                cout<<" find no matching in frame_index_list!"<<endl;
                return;
            }
            
            std::cout << "msfl_timer: " << record_data.msfl_timer << std::endl;
            if (record_data.msfl_timer < start_timestamp) {
                index_it += std::max(int((start_timestamp - record_data.msfl_timer) / 300), 1);
                return;
            }

            std::cout << "images_timer: " << std::endl;
            for (auto it = record_data.images_timer.begin(); it != record_data.images_timer.end(); ++it) {
                std::cout << it->first << " => " << it->second << std::endl;
            }

            if (append_channels) {
                unsigned long long search_timestamp = 0;
                for (auto it = record_data.images_timer.begin(); it != record_data.images_timer.end(); ++it) {
                    if (it->second != 0) {
                        search_timestamp = it->second;
                        break;
                    }
                }

                if (search_timestamp != 0) {
                    for (auto index:camera_index) {
                        if (record_data.images_timer.count(index) == 0) {
                            if (img_pathes_in_timestamp[index].count(search_timestamp) != 0) {
                                record_data.images_timer[index] = search_timestamp;
                            } else {
                                record_data.images_timer[index] = 0;
                                unsigned long long minval = 100000000;
                                unsigned long long timestamp_nearest = 0;
                                for (auto it = img_pathes_in_timestamp[index].begin(); it != img_pathes_in_timestamp[index].end(); ++it) {
                                    unsigned long long offset;
                                    if (it->first >= search_timestamp) {
                                        offset = it->first - search_timestamp;
                                    } else {
                                        offset = search_timestamp - it->first;
                                    }

                                    if (offset < minval) {
                                       timestamp_nearest = it->first;
                                       minval = offset;
                                    }
                                }
                                
                                if (minval < 100) {
                                    record_data.images_timer[index] = timestamp_nearest;
                                }
                            }
                        }
                    }
                    
                    std::cout << "expand images_timer: " << std::endl;
                    for (auto it = record_data.images_timer.begin(); it != record_data.images_timer.end(); ++it) {
                        std::cout << it->first << " => " << it->second << std::endl;
                    }
                }
            }

            //依次publish数据
            cv::Mat img;
            for (auto index:camera_index)
            {
                // std::cout<<"cam id: "<<index<<"  timestamp: "<<record_data.images_timer[index]<<std::endl;
                auto camera_msg = readImage(index,(record_data.images_timer[index]/1)*1);
                if(camera_msg!=nullptr){
                    cam_pubs[index]->publish(*camera_msg);
                    RCLCPP_INFO(this->get_logger(), "camera index:%d id:%s, timestamp: %lld", index,camera_msg->header.frame_id.c_str(),get_timestamp_ms(camera_msg->header));  
                }
                // else{
                //     RCLCPP_INFO(this->get_logger(), "get image failed");
                // }
                // if(camera_msg != nullptr){
                //     cv_bridge::CvImagePtr cv_ptr = cv_bridge::toCvCopy(camera_msg, sensor_msgs::image_encodings::TYPE_8UC3);
                //     cv::resize(cv_ptr->image, img, cv::Size(608, 608));
                // }
                if(camera_msg!=nullptr && index==display_camera_index){
                    cv_bridge::CvImagePtr cv_ptr = cv_bridge::toCvCopy(camera_msg, sensor_msgs::image_encodings::TYPE_8UC3);
                    cv::resize(cv_ptr->image, img, cv::Size(608, 608));
                }
            }

            for (auto index:lidar_index)
            {
                // std::cout<<"lidar id: "<<index<<"  timestamp: "<<record_data.lidars_timer[index]<<std::endl;
                auto lidar_msg = readLidar(index,(record_data.lidars_timer[index]/1)*1);
                if(lidar_msg.height>0){
                    lidar_pubs[index]->publish(lidar_msg);
                    RCLCPP_INFO(this->get_logger(), "lidar index:%d id:%s, timestamp: %lld",index, lidar_msg.header.frame_id.c_str(),get_timestamp_ms(lidar_msg.header));  
                }
                // else{
                //     RCLCPP_INFO(this->get_logger(), "get lidar failed");
                // }
            }

            auto msfl_msg = readMSFL(record_data.msfl_output, *index_it);
            msfl_pub->publish(msfl_msg);
            RCLCPP_INFO(this->get_logger(), "msfl   id:%s, timestamp: %lld",msfl_msg.header.frame_id.c_str(), get_timestamp_ms(msfl_msg.header));
            
            index_it++;
            RCLCPP_INFO(this->get_logger(), "================= end ======================== frame_num = %d\n", *index_it);
            
            if(sync_play_flag_){
                if(img.empty()) img = cv::Mat(608,608, CV_8UC3, cv::Scalar(0,0,0));
                cv::imshow("sync_front_center_img", img);
                if(sync_character_=='q'){
                    sync_character_ = cv::waitKey(0);
                }else{
                    sync_character_ = cv::waitKey(1);
                }
            }
        }else{
            cout<<"data read finished! data publishing stop!"<<endl;
        }
    }

    void params_declare()
    {
        this->declare_parameter("data_path", "");
        this->declare_parameter("start_frame", 0);
        this->declare_parameter("start_timestamp", 0);
        this->declare_parameter("freq", 200);
        this->declare_parameter("single_mode", false);
        this->declare_parameter("sync_play", true);
        this->declare_parameter("play_type", 0);
        this->declare_parameter("append_channels", false);
        this->declare_parameter("display_camera_index", 1); // 添加这一行
    }

    std::string data_path;
    std::string custom_data_dir;
    std::string time_suffix;
    std::string file_name;
    std::vector<std::string> file_list;
    std::vector<FrameIndex> frame_index_list;
    int freq;
    // 生效的传感器索引，需要和OUTPUT的对应
    vector<int> camera_index = {0,1,2,3,4,5,6}; 
    vector<int> lidar_index = {0,1,2,3,4};

    std::vector<std::string> log_path ;
    vector<int> valid_frame_index;
    vector<int>::iterator index_it;
    bool single_mode = false;
    vector<int>::iterator single_index;
    SelectReader<DataStruct>* final_track_box_reader = NULL;
    std::vector<SelectReader<DataStruct>*> final_track_box_reader_list;
    int start_frame = 0;
    int play_type = 0;
    bool append_channels = false;
    unsigned long long start_timestamp = 0;
    std::vector<int> ids;
    int display_camera_index = 1; // 添加这一行，作为默认值
    std::map<int, std::map<unsigned long long, std::string>> img_pathes_in_timestamp;
    std::map<int, std::map<unsigned long long, std::string>> lidar_pathes_in_timestamp;

    // 为每个传感器创建发布器
    typedef rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr CamPub;
    typedef rclcpp::Publisher<sensor_msgs::msg::PointCloud2>::SharedPtr LidarPub;
    typedef rclcpp::Publisher<msfl_msgs::msg::MSFLTotalOut>::SharedPtr MsflPub;

    vector<CamPub> cam_pubs;
    vector<LidarPub> lidar_pubs;
    MsflPub msfl_pub;
    std::vector<std::string> msfl_path;

    rclcpp::TimerBase::SharedPtr timer_;

    //receive for Sync
    bool sync_play_flag_;
    char sync_character_ = 'q';
};


int main(int argc, char const *argv[])
{
    rclcpp::init(argc,argv);
    rclcpp::spin(std::make_shared<DataReaderByTimestampNode>());
    rclcpp::shutdown();
    return 0;
}
