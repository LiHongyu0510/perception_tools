#include <fstream>  
#include <iostream>  
#include <memory>  
#include <vector>  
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
#include "perception_msgs/msg/perception_output.hpp"


using namespace std;


sensor_msgs::msg::Image::SharedPtr readImage(std::string image_path, const std::string frame_id)
{
    cv::Mat image;
    sensor_msgs::msg::Image::SharedPtr ros_image;  
    unsigned long long timestamp;
    try{ 
        timestamp = std::atoll(splitStr(splitStr(splitStr(image_path, "/").back(), "_")[1], ".")[0].c_str());
        image = cv::imread(image_path);
    }catch(...){
        return ros_image;
    }
    
    std_msgs::msg::Header header;

    uint64_t sec = timestamp / 1000;  
    uint64_t nsec = (timestamp % 1000) * 1000000;
    builtin_interfaces::msg::Time ros2_time;  
    ros2_time.sec = sec;  
    ros2_time.nanosec = nsec;  
    header.stamp = ros2_time; 

    header.frame_id = frame_id;
    cv_bridge::CvImage cv_image(header, sensor_msgs::image_encodings::BGR8, image);  
    ros_image = cv_image.toImageMsg();
    return ros_image;
}

sensor_msgs::msg::PointCloud2 readLidar(std::string bin_path, const std::string frame_id)
{
    unsigned long long timestamp = std::atoll(splitStr(splitStr(splitStr(bin_path, "/").back(), "_")[1], ".")[0].c_str());
    std_msgs::msg::Header header;

    uint64_t sec = timestamp / 1000;  
    uint64_t nsec = (timestamp % 1000) * 1000000; 
    
    builtin_interfaces::msg::Time ros2_time;  
    ros2_time.sec = sec;  
    ros2_time.nanosec = nsec;  
    
    header.stamp = ros2_time;
    header.frame_id = frame_id;

    auto point_cloud = getLidarPcl(bin_path);
    sensor_msgs::msg::PointCloud2 point_cloud_msg;
    point_cloud_msg.header=header;
    pcl::toROSMsg(*point_cloud,point_cloud_msg);
    point_cloud_msg.header = header;
    return point_cloud_msg;
}

class DataReaderNode : public rclcpp::Node {  
public:  
    DataReaderNode() : Node("data_reader_node") 
    {   
        multi_image_path_map = getPathInFolder(camera_index, data_path+"/perception/record/image/image");
        multi_lidar_path_map = getPathInFolder(lidar_index, data_path+"/perception/record/lidar_xyzi/lidar");
        cam0_iter_ = multi_image_path_map[0].begin();
        lidar0_iter_ = multi_lidar_path_map[0].begin();
        msfl_path_ = getSpecificFiles((data_path+"/perception/data").c_str(), "PERCEPTION_ALG_RUN");
        
        cam0_publisher_ = this->create_publisher<sensor_msgs::msg::Image>("/surrounding_front/rgb/image_raw", 5);  
        lidar_publisher_ = this->create_publisher<sensor_msgs::msg::PointCloud2>("/rslidar_points", 5);
        msfl_publisher_ = this->create_publisher<msfl_msgs::msg::MSFLTotalOut>("/msfl/msfltotalout", 10);

        // 设置定时器来周期性地读取和发布数据
        timer_ = this->create_wall_timer(std::chrono::milliseconds(1000), std::bind(&DataReaderNode::timer_callback, this)); 
        timer_msfl_ = this->create_wall_timer(std::chrono::milliseconds(1000), std::bind(&DataReaderNode::msfl_callback, this)); 
    }

private:  
    void timer_callback()
    {
        auto camera_msg = readImage(cam0_iter_->second,std::to_string(cam0_iter_->first));
        cam0_publisher_->publish(*camera_msg);
        RCLCPP_INFO(this->get_logger(), "camera id:%s, timestamp: %lf", camera_msg->header.frame_id.c_str(),camera_msg->header.stamp.sec+camera_msg->header.stamp.nanosec/1e9);  
        
        auto lidar_msg = readLidar(lidar0_iter_->second, std::to_string(lidar0_iter_->first));
        lidar_publisher_->publish(lidar_msg);
        RCLCPP_INFO(this->get_logger(), "lidar  id:%s, timestamp: %lf", lidar_msg.header.frame_id.c_str(),lidar_msg.header.stamp.sec+lidar_msg.header.stamp.nanosec/1e9);  

        cam0_iter_++;
        lidar0_iter_++;
    }

    void msfl_callback()
    {
        // auto msfl_msg=readMSFL(msfl_path_, count_,"msfl", false);
        // msfl_publisher_->publish(msfl_msg);
        // RCLCPP_INFO(this->get_logger(), "msfl   id:%s, timestamp: %lf",msfl_msg.header.frame_id.c_str(), msfl_msg.header.stamp.sec+msfl_msg.header.stamp.nanosec/1e9);
        // count_++;
    }

    std::string data_path = "/mnt/Data/datasets/test_case";     // 替换为你的二进制文件路径  
    // std::string data_path = "/home/lucas/test_case";
    // camera index
    vector<int> camera_index = {0};                             
    std::map<int, map<int, string>> multi_image_path_map;
    std::map<int, std::string>::iterator cam0_iter_;
    rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr cam0_publisher_;  
    // lidar index
    vector<int> lidar_index = {0}; 
    std::map<int, map<int, string>,std::less<int>> multi_lidar_path_map;
    std::map<int, std::string>::iterator lidar0_iter_;
    rclcpp::Publisher<sensor_msgs::msg::PointCloud2>::SharedPtr lidar_publisher_;  

    // msfl index
    rclcpp::Publisher<msfl_msgs::msg::MSFLTotalOut>::SharedPtr msfl_publisher_;  
    std::vector<std::string> msfl_path_;
    unsigned long long count_ = 0;

    rclcpp::TimerBase::SharedPtr timer_;
    rclcpp::TimerBase::SharedPtr timer_msfl_;
};


int main(int argc, char const *argv[])
{
    rclcpp::init(argc,argv);
    rclcpp::spin(std::make_shared<DataReaderNode>());
    rclcpp::shutdown();
    return 0;
}
