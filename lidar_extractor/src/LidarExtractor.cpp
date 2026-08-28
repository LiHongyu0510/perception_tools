#include <fstream>  
#include <iostream>  
#include <filesystem>
#include <memory>  
#include <vector>  
#include "FileUtil.hpp"

#include "rclcpp/rclcpp.hpp"  
#include "sensor_msgs/msg/image.hpp"  
#include "cv_bridge/cv_bridge.hpp"
#include "sensor_msgs/msg/point_cloud2.hpp"  
#include "sensor_msgs/point_cloud2_iterator.hpp"  

#include "msfl_msgs/msg/msfl_total_out.hpp"
#include "custom/BaseRead.hpp"
#include "custom/SelectReader.hpp"
#include "include/PerceptionRecord.h"
#include <pcl/io/io.h>
#include <pcl/io/pcd_io.h>	//pcd 读写类相关的头文件
#include <pcl_conversions/pcl_conversions.h>

using namespace std;
using sensor_msgs::msg::PointCloud2;
using sensor_msgs::msg::PointField;

// SDK related
typedef enum {
  kIndustryLidarType = 1,
  kVehicleLidarType = 2,
  kDirectLidarType = 4,
  kLivoxLidarType = 8
} LidarProtoType;

typedef struct {
  LidarProtoType lidar_type;
  uint32_t handle;
  bool extrinsic_enable;
  uint32_t point_num;
  uint8_t data_type;
  uint8_t line_num;
  uint64_t time_stamp;
  uint64_t point_interval;
  std::vector<uint8_t> raw_data;
} RawPacket;

typedef struct {
  int32_t x;            /**< X axis, Unit:mm */
  int32_t y;            /**< Y axis, Unit:mm */
  int32_t z;            /**< Z axis, Unit:mm */
  uint8_t reflectivity; /**< Reflectivity */
  uint8_t tag;          /**< Tag */
} LivoxLidarCartesianHighRawPoint;


int readBINfile(const std::string finname, pcl::PointCloud<pcl::PointXYZI>& cloud)
{
	FILE* stream = fopen(finname.c_str(), "rb");
	int cc = 0;
	pcl::PointXYZI p;
	while (!feof(stream))        //循环读取文件中的数据，直到检测到文件结束标志
	{
		fread(&(p.x), sizeof(float), 1, stream);
		fread(&(p.y), sizeof(float), 1, stream);
		fread(&(p.z), sizeof(float), 1, stream);
		fread(&(p.intensity), sizeof(float), 1, stream);
		//cc++;

		//p.x = p.x / 1000;
		//p.y = p.y / 1000;
		//p.z = p.z / 1000;

		//if (cc == 256001)
		//	printf("%f,%f,%f\n", p.x, p.y, p.z);
		cloud.push_back(p);
		
	} 

/*	struct mydata buf; 
	int count = 0;
	while (fread(&buf, sizeof(buf), 1, stream) > 0)
	{
		p.x = buf.x / 1000;
		p.y = buf.y / 1000;
		p.z = buf.z / 1000;
		cloud.push_back(p);
	}  */

	fclose(stream);
	return 0;
}

int saveBINfile(pcl::PointCloud<pcl::PointXYZI>& cloud, std::string file_path)
{
	FILE* stream = fopen(file_path.c_str(), "wb");

	for (int i = 0; i < cloud.points.size(); i++)
	{
		fwrite((char*)(&(cloud.points[i].x)), sizeof(float), 1, stream);
		fwrite((char*)(&(cloud.points[i].y)), sizeof(float), 1, stream);
		fwrite((char*)(&(cloud.points[i].z)), sizeof(float), 1, stream);
		fwrite((char*)(&(cloud.points[i].intensity)), sizeof(float), 1, stream);
	}
	fclose(stream);

	return 0;
}

void readRawData(std::string file_path, std::string output_path, std::string output_type, int & frame_num) {

    std::ifstream infile(file_path.c_str(), std::ios::in | std::ios::binary);

    if (!infile.is_open()) {
        return;
    }

    int pos1 = file_path.find_last_of("/\\");
    std::string file_folder = file_path.substr(0, pos1);
    std::string file_name = file_path.substr(pos1 + 1);
    int pos2 = file_folder.find_last_of("/\\");
    std::string topic_name = file_folder.substr(pos2 + 1);
    std::string file_folder_pa =  file_folder.substr(0, pos2);
    std::string save_folder;
    if (output_path.compare("") == 0) {
        save_folder = file_folder_pa.substr(0, file_folder_pa.find_last_of("/\\")) + "/"+ output_type + "/" + topic_name + "/";
    } else {
        save_folder = output_path + "/"+ output_type + "/" + topic_name + "/";
    }
    //std::cout << "------------" << std::endl;
    //std::cout << file_folder << std::endl;
    //std::cout << file_name << std::endl;
    //std::cout << topic_name << std::endl;
    //std::cout << file_folder_pa << std::endl;
    //std::cout << save_folder << std::endl;
    //std::cout << "------------" << std::endl;
    if (std::filesystem::create_directories(save_folder)) {
        //std::cout << "Failed to create path:" << save_folder << std::endl;
        //return;
    }

    while (!infile.eof()) {
        uint8_t data_id0;
        uint8_t data_id1;
        uint16_t data_length = 0;
        uint32_t raw_data_size = 0;
        RawPacket pkt;
        memset((char *)(&pkt), 0x00, sizeof(pkt));
        infile.read(reinterpret_cast<char*>(&data_id0), sizeof(data_id0));
        infile.read(reinterpret_cast<char*>(&data_id1), sizeof(data_id1));
        printf("frame_num: %d\n", frame_num);
        if (data_id0 == 0xaa && data_id1 == 0xbb)
        {
            infile.read(reinterpret_cast<char*>(&data_length), sizeof(data_length));
            infile.read(reinterpret_cast<char*>(&pkt.lidar_type), sizeof(pkt.lidar_type));
            infile.read(reinterpret_cast<char*>(&pkt.handle), sizeof(pkt.handle));
            infile.read(reinterpret_cast<char*>(&pkt.extrinsic_enable), sizeof(pkt.extrinsic_enable));
            infile.read(reinterpret_cast<char*>(&pkt.point_num), sizeof(pkt.point_num));
            infile.read(reinterpret_cast<char*>(&pkt.data_type), sizeof(pkt.data_type));
            infile.read(reinterpret_cast<char*>(&pkt.line_num), sizeof(pkt.line_num));
            infile.read(reinterpret_cast<char*>(&pkt.time_stamp), sizeof(pkt.time_stamp));
            infile.read(reinterpret_cast<char*>(&pkt.point_interval), sizeof(pkt.point_interval));
            infile.read(reinterpret_cast<char*>(&raw_data_size), sizeof(raw_data_size));
            //printf("data_id: %x,%x\n",data_id0, data_id1);
            //printf("data_length: %u\n",data_length);
            //printf("lidar_type: %d\n", pkt.lidar_type);
            //printf("handle: %u\n", pkt.handle);
            //printf("extrinsic_enable: %d\n", pkt.extrinsic_enable);
            //printf("point_num: %u\n", pkt.point_num);
            //printf("data_type: %u\n", pkt.data_type);
            //printf("line_num: %u\n", pkt.line_num);
            //printf("time_stamp: %llu, %llu\n", pkt.time_stamp, pkt.time_stamp/1000000);
            //printf("point_interval: %llu\n", pkt.point_interval);
            //printf("raw_data_size: %u\n", raw_data_size);  
            pkt.raw_data.resize(raw_data_size);
            infile.read(reinterpret_cast<char*>(pkt.raw_data.data()), raw_data_size);
            //printf("pkt.raw_data.size: %u , %d\n", pkt.raw_data.size(), sizeof(LivoxLidarCartesianHighRawPoint));  
            //for (uint32_t i = 0; i < pkt.raw_data.size(); i++) {
            //    printf("%u, ", pkt.raw_data[i]);
            //}
            //printf("\n");
            pcl::PointCloud<pcl::PointXYZI>::Ptr points_pcl(new pcl::PointCloud<pcl::PointXYZI>);
            uint8_t* raw_data = pkt.raw_data.data();
            for (uint32_t i = 0; i < pkt.point_num; i++) {
                LivoxLidarCartesianHighRawPoint raw_point ;  // note: this struct'size is relative to different platform setting
                
                raw_point.x = *((int32_t *)(raw_data+i*14));
                raw_point.y = *((int32_t *)(raw_data+i*14+4));
                raw_point.z = *((int32_t *)(raw_data+i*14+8));
                raw_point.reflectivity = *((uint8_t *)(raw_data+i*14+12));
                
                pcl::PointXYZI point;
                if (pkt.extrinsic_enable) {
                    point.x = raw_point.x / 1000.0;
                    point.y = raw_point.y / 1000.0;
                    point.z = raw_point.z / 1000.0;
                } else {
                    point.x = (raw_point.x * 1 +
                                raw_point.y * 0 +
                                raw_point.z * 0 + 0) / 1000.0;
                    point.y = (raw_point.x* 0 +
                                raw_point.y * 1 +
                                raw_point.z * 0 + 0) / 1000.0;
                    point.z = (raw_point.x * 0 +
                                raw_point.y * 0 +
                                raw_point.z * 1 + 0) / 1000.0;
                }
                point.intensity = raw_point.reflectivity;
                points_pcl->points.push_back(point);
                //printf("(%d,%d,%d,%d,%d), ", raw_point.x, raw_point.y, raw_point.z, raw_point.reflectivity, raw_point.tag);
            } 
            //printf("\n");
            points_pcl->width = points_pcl->points.size();
            points_pcl->height = 1;

            if (output_type.compare("bin") == 0) {
                std::string save_path = save_folder + std::to_string(frame_num) + "_" + std::to_string(pkt.time_stamp/1000000) +".bin";  
                saveBINfile(*points_pcl, save_path);
                printf("%s\n", save_path.c_str());  
            } else {    
                std::string save_path = save_folder + std::to_string(frame_num) + "_" + std::to_string(pkt.time_stamp/1000000) +".pcd";  
                pcl::io::savePCDFileASCII(save_path.c_str(), *points_pcl);
                printf("%s\n", save_path.c_str());  
            }
        }
        pkt.raw_data.clear();

        if (frame_num > 100) {
            break;  
        }
        frame_num++;
    }
 
    if (infile.is_open()) {
        infile.close();
    }
}

bool parsePointCloud2(std::ifstream &file, PointCloud2::Ptr &cloud)
{
    if (!file.is_open())
    {
        std::cerr << "File not open!" << std::endl;
        return false;
    }

    uint16_t data_id;
    uint32_t data_length;

    while (file.read(reinterpret_cast<char*>(&data_id), sizeof(data_id)))
    {
        file.read(reinterpret_cast<char*>(&data_length), sizeof(data_length));

        // 读取header信息
        file.read(reinterpret_cast<char*>(&cloud->header.stamp.sec), sizeof(cloud->header.stamp.sec));
        file.read(reinterpret_cast<char*>(&cloud->header.stamp.nanosec), sizeof(cloud->header.stamp.nanosec));

        uint16_t frame_id_size;
        file.read(reinterpret_cast<char*>(&frame_id_size), sizeof(frame_id_size));
        cloud->header.frame_id.resize(frame_id_size);
        file.read(&cloud->header.frame_id[0], frame_id_size);

        // 读取点云基本信息
        file.read(reinterpret_cast<char*>(&cloud->height), sizeof(cloud->height));
        file.read(reinterpret_cast<char*>(&cloud->width), sizeof(cloud->width));
        file.read(reinterpret_cast<char*>(&cloud->is_bigendian), sizeof(cloud->is_bigendian));
        file.read(reinterpret_cast<char*>(&cloud->point_step), sizeof(cloud->point_step));
        file.read(reinterpret_cast<char*>(&cloud->row_step), sizeof(cloud->row_step));
        file.read(reinterpret_cast<char*>(&cloud->is_dense), sizeof(cloud->is_dense));

        // 读取字段信息
        uint16_t num_fields;
        file.read(reinterpret_cast<char*>(&num_fields), sizeof(num_fields));
        cloud->fields.resize(num_fields);
        for (auto &field : cloud->fields)
        {
            uint32_t name_length;
            file.read(reinterpret_cast<char*>(&name_length), sizeof(name_length));
            field.name.resize(name_length);
            file.read(&field.name[0], name_length);
            file.read(reinterpret_cast<char*>(&field.offset), sizeof(field.offset));
            file.read(reinterpret_cast<char*>(&field.datatype), sizeof(field.datatype));
            file.read(reinterpret_cast<char*>(&field.count), sizeof(field.count));
        }

        // 读取实际点云数据
        uint32_t data_size;
        file.read(reinterpret_cast<char*>(&data_size), sizeof(data_size));
        cloud->data.resize(data_size);
        file.read(reinterpret_cast<char*>(cloud->data.data()), data_size);

        return true;
    }

    return false;
}

void readPointCloud2(std::string file_path, std::string output_path, std::string output_type, int & frame_num) {

    std::ifstream infile(file_path.c_str(), std::ios::in | std::ios::binary);

    if (!infile.is_open()) {
        return;
    }

    int pos1 = file_path.find_last_of("/\\");
    std::string file_folder = file_path.substr(0, pos1);
    std::string file_name = file_path.substr(pos1 + 1);
    int pos2 = file_folder.find_last_of("/\\");
    std::string topic_name = file_folder.substr(pos2 + 1);
    std::string file_folder_pa =  file_folder.substr(0, pos2);
    std::string save_folder;
    if (output_path.compare("") == 0) {
        save_folder = file_folder_pa.substr(0, file_folder_pa.find_last_of("/\\")) + "/"+ output_type + "/" + topic_name + "/";
    } else {
        save_folder = output_path + "/"+ output_type + "/" + topic_name + "/";
    }
    //std::cout << "------------" << std::endl;
    //std::cout << file_folder << std::endl;
    //std::cout << file_name << std::endl;
    //std::cout << topic_name << std::endl;
    //std::cout << file_folder_pa << std::endl;
    //std::cout << save_folder << std::endl;
    //std::cout << "------------" << std::endl;
    if (std::filesystem::create_directories(save_folder)) {
        //std::cout << "Failed to create path:" << save_folder << std::endl;
        //return;
    }

    PointCloud2::Ptr cloud(new PointCloud2);
    while (parsePointCloud2(infile, cloud))
    {
        printf("frame_num: %d\n", frame_num);
        pcl::PCLPointCloud2 pcl_cloud;
        pcl_conversions::toPCL(*cloud, pcl_cloud);

        unsigned long long time_stamp = (unsigned long long)(cloud->header.stamp.sec*1000.0+cloud->header.stamp.nanosec/1e6);
        if (output_type.compare("bin") == 0) {
            std::string save_path = save_folder + std::to_string(frame_num) + "_" + std::to_string(time_stamp) +".bin";  
            pcl::PointCloud<pcl::PointXYZI>::Ptr points_pcl(new pcl::PointCloud<pcl::PointXYZI>);
            fromPCLPointCloud2 (pcl_cloud, *points_pcl);
            saveBINfile(*points_pcl, save_path);
            printf("%s\n", save_path.c_str());  
        } else {    
            std::string save_path = save_folder + std::to_string(frame_num) + "_" + std::to_string(time_stamp) +".pcd";  
            pcl::io::savePCDFile(save_path, pcl_cloud);
            printf("%s\n", save_path.c_str());  
        }

        frame_num++;
    }
 
    if (infile.is_open()) {
        infile.close();
    }
}



typedef struct {
  float x;            /**< X axis, Unit:m */
  float y;            /**< Y axis, Unit:m */
  float z;            /**< Z axis, Unit:m */
  float reflectivity; /**< Reflectivity   */
  uint8_t tag;        /**< Livox point tag   */
  uint8_t line;       /**< Laser line id     */
  double timestamp;   /**< Timestamp of point*/
} LivoxPointXyzrtlt;

typedef struct{
    int16_t x;
    int16_t y;
    int16_t z;
    uint8_t intensity;
    uint8_t tag;
} PointXYZIT;

typedef struct{
    uint64_t timestamp;
    uint16_t points_num;
    std::vector<PointXYZIT> points;
} StoragePacketXYZIT;

void InitPointcloud2MsgHeader(PointCloud2::Ptr & cloud) {
  cloud->header.frame_id.assign("");
  cloud->height = 1;
  cloud->width = 0;
  cloud->fields.resize(7);
  cloud->fields[0].offset = 0;
  cloud->fields[0].name = "x";
  cloud->fields[0].count = 1;
  cloud->fields[0].datatype = PointField::FLOAT32;
  cloud->fields[1].offset = 4;
  cloud->fields[1].name = "y";
  cloud->fields[1].count = 1;
  cloud->fields[1].datatype = PointField::FLOAT32;
  cloud->fields[2].offset = 8;
  cloud->fields[2].name = "z";
  cloud->fields[2].count = 1;
  cloud->fields[2].datatype = PointField::FLOAT32;
  cloud->fields[3].offset = 12;
  cloud->fields[3].name = "intensity";
  cloud->fields[3].count = 1;
  cloud->fields[3].datatype = PointField::FLOAT32;
  cloud->fields[4].offset = 16;
  cloud->fields[4].name = "tag";
  cloud->fields[4].count = 1;
  cloud->fields[4].datatype = PointField::UINT8;
  cloud->fields[5].offset = 17;
  cloud->fields[5].name = "line";
  cloud->fields[5].count = 1;
  cloud->fields[5].datatype = PointField::UINT8;
  cloud->fields[6].offset = 18;
  cloud->fields[6].name = "timestamp";
  cloud->fields[6].count = 1;
  cloud->fields[6].datatype = PointField::FLOAT64;
  cloud->point_step = sizeof(LivoxPointXyzrtlt);
}

bool parsePacketXYZIT(std::ifstream &file, PointCloud2::Ptr &cloud)
{
    if (!file.is_open())
    {
        std::cerr << "File not open!" << std::endl;
        return false;
    }
    
    //std::cout << "11111111" << std::endl;
    auto pkt_prt = std::make_shared<StoragePacketXYZIT>();
    //std::cout << "22222" << std::endl;
    
    uint16_t data_id = 0;

    while (file.read(reinterpret_cast<char*>(&data_id), sizeof(data_id)))
    {
        InitPointcloud2MsgHeader(cloud);
        cloud->point_step = sizeof(LivoxPointXyzrtlt);
        cloud->is_bigendian = false;
        cloud->is_dense     = true;


        //std::cout << "data_id: " << data_id << std::endl;
        file.read(reinterpret_cast<char*>(&pkt_prt->timestamp), sizeof(StoragePacketXYZIT::timestamp));
        //std::cout << "timestamp: " << pkt_prt->timestamp << std::endl;
        file.read(reinterpret_cast<char*>(&pkt_prt->points_num), sizeof(StoragePacketXYZIT::points_num));
        //std::cout << "points_num: " << pkt_prt->points_num << std::endl;
        pkt_prt->points.resize(pkt_prt->points_num);

        //std::cout << "read pkt_prt->points size: " << pkt_prt->points_num * sizeof(PointXYZIT) << ", sizeof(PointXYZIT):" << sizeof(PointXYZIT) << std::endl;
        std::vector<LivoxPointXyzrtlt> livox_points;
        for(size_t i = 0; i < pkt_prt->points_num; ++i)
        {
            file.read(reinterpret_cast<char*>(&pkt_prt->points[i]), sizeof(PointXYZIT));

            LivoxPointXyzrtlt point;
            point.x = static_cast<float>(pkt_prt->points[i].x) / 100.0;
            point.y = static_cast<float>(pkt_prt->points[i].y) / 100.0;
            point.z = static_cast<float>(pkt_prt->points[i].z) / 100.0;
            point.reflectivity = static_cast<float>(pkt_prt->points[i].intensity);
            // std::cout << "x:" << pkt_prt->points[i].x << ", after x:" << point.x << std::endl;
            // std::cout << "y:" << pkt_prt->points[i].y << ", after y:" << point.y << std::endl;
            // std::cout << "z:" << pkt_prt->points[i].z << ", after z:" << point.z << std::endl;
            // std::cout << "i:" << pkt_prt->points[i].intensity << ", after i:" << point.reflectivity << std::endl;
            point.tag = pkt_prt->points[i].tag;
            // point.line = pkt_prt->points[i].line;
            point.line = 1;
            point.timestamp = 0;
            livox_points.push_back(std::move(point));
        }
        // file.read(reinterpret_cast<char*>(&pkt_prt->points), pkt_prt->points_num * sizeof(PointXYZIT));
        //std::cout << "points size: " << pkt_prt->points_num * sizeof(PointXYZIT) << std::endl;

        // std::vector<LivoxPointXyzrtlt> livox_points;
        // for(size_t i = 0; i < pkt_prt->points_num; ++i)
        // {
        //     file.read(reinterpret_cast<char*>(&pkt_prt->points[i]), sizeof(PointXYZIT));

        //     LivoxPointXyzrtlt point;
        //     point.x = static_cast<float>(pkt_prt->points[i].x) / 100.0;
        //     point.y = static_cast<float>(pkt_prt->points[i].y) / 100.0;
        //     point.z = static_cast<float>(pkt_prt->points[i].z) / 100.0;
        //     point.reflectivity = static_cast<float>(pkt_prt->points[i].intensity) / 100.0;
        //     // std::cout << "x:" << pkt_prt->points[i].x << ", after x:" << point.x << std::endl;
        //     // std::cout << "y:" << pkt_prt->points[i].y << ", after y:" << point.y << std::endl;
        //     // std::cout << "z:" << pkt_prt->points[i].z << ", after z:" << point.z << std::endl;
        //     // std::cout << "i:" << pkt_prt->points[i].intensity << ", after i:" << point.reflectivity << std::endl;
        //     point.tag = pkt_prt->points[i].tag;
        //     point.line = 1;
        //     point.timestamp = 0;
        //     livox_points.push_back(std::move(point));
        // }
        

        cloud->width = pkt_prt->points_num;
        cloud->row_step = cloud->width * cloud->point_step;

        //std::cout << "33333" << std::endl;
        cloud->header.stamp = rclcpp::Time(pkt_prt->timestamp);
        //std::cout << "4444" << std::endl;

        //std::cout << "5555" << std::endl;
        cloud->data.resize(pkt_prt->points_num * sizeof(LivoxPointXyzrtlt));
        memcpy(cloud->data.data(), livox_points.data(), pkt_prt->points_num * sizeof(LivoxPointXyzrtlt));
        //std::cout << "6666" << std::endl;

        return true;
    }

    return false;
}

void readPacketXYZIT(std::string file_path, std::string output_path, std::string output_type, int & frame_num) {

    std::ifstream infile(file_path.c_str(), std::ios::in | std::ios::binary);

    if (!infile.is_open()) {
        return;
    }

    int pos1 = file_path.find_last_of("/\\");
    std::string file_folder = file_path.substr(0, pos1);
    std::string file_name = file_path.substr(pos1 + 1);
    int pos2 = file_folder.find_last_of("/\\");
    std::string topic_name = file_folder.substr(pos2 + 1);
    std::string file_folder_pa =  file_folder.substr(0, pos2);
    std::string save_folder;
    if (output_path.compare("") == 0) {
        save_folder = file_folder_pa.substr(0, file_folder_pa.find_last_of("/\\")) + "/"+ output_type + "/" + topic_name + "/";
    } else {
        save_folder = output_path + "/"+ output_type + "/" + topic_name + "/";
    }
    //std::cout << "------------" << std::endl;
    //std::cout << file_folder << std::endl;
    //std::cout << file_name << std::endl;
    //std::cout << topic_name << std::endl;
    //std::cout << file_folder_pa << std::endl;
    //std::cout << save_folder << std::endl;
    //std::cout << "------------" << std::endl;
    if (std::filesystem::create_directories(save_folder)) {
        //std::cout << "Failed to create path:" << save_folder << std::endl;
        //return;
    }

    PointCloud2::Ptr cloud(new PointCloud2);
    while (parsePacketXYZIT(infile, cloud))
    {
        printf("frame_num: %d\n", frame_num);
        pcl::PCLPointCloud2 pcl_cloud;
        pcl_conversions::toPCL(*cloud, pcl_cloud);

        unsigned long long time_stamp = (unsigned long long)(cloud->header.stamp.sec*1000.0+cloud->header.stamp.nanosec/1e6);
        if (output_type.compare("bin") == 0) {
            std::string save_path = save_folder + std::to_string(frame_num) + "_" + std::to_string(time_stamp) +".bin";  
            pcl::PointCloud<pcl::PointXYZI>::Ptr points_pcl(new pcl::PointCloud<pcl::PointXYZI>);
            fromPCLPointCloud2 (pcl_cloud, *points_pcl);
            saveBINfile(*points_pcl, save_path);
            printf("%s\n", save_path.c_str());  
        } else {    
            std::string save_path = save_folder + std::to_string(frame_num) + "_" + std::to_string(time_stamp) +".pcd";  
            pcl::io::savePCDFile(save_path, pcl_cloud);
            printf("%s\n", save_path.c_str());  
        }

        frame_num++;
    }
 
    if (infile.is_open()) {
        infile.close();
    }
}


class LidarExtractor : public rclcpp::Node {  
public:  
    LidarExtractor() : Node("lidar_extractor_node") 
    {   
        params_declare();
        
        data_path = this->get_parameter("data_path").as_string();
        output_path = this->get_parameter("output_path").as_string();
        output_type = this->get_parameter("output_type").as_string();

        std::cout << "data_path:" << data_path << std::endl;
        std::cout << "output_path:" << output_path << std::endl;
        std::cout << "output_type:" << output_type << std::endl;
    }

    void run(){
        for (auto i : lidar_index) {
            std::string dir = data_path + "/" + lidarid2name[i];
            std::cout<<"@@@ dir : "<<dir<<std::endl;
            std::vector<cv::String> pathes_in_frame;
            cv::glob(dir, pathes_in_frame, false);
            int frame_num = 0;
            for (int j = 0; j < pathes_in_frame.size(); j++) {
                std::string file_path = pathes_in_frame[j];
                // std::cout << file_path << std::endl;

                //readRawData(file_path, output_path, output_type, frame_num);
                //readPointCloud2(file_path, output_path, output_type, frame_num);
                readPacketXYZIT(file_path, output_path, output_type, frame_num);
            }
        }
        std::cout << "lidar_extractor finished!"  << std::endl;
    }

private:

    void params_declare()
    {
        this->declare_parameter("data_path", "/mnt/data-pb/20240611_163206");
        this->declare_parameter("output_path", "");
        this->declare_parameter("output_type", "pcd");
    }
    vector<int> lidar_index = {1,2,3,4};
    std::string data_path;
    std::string output_path;
    std::string output_type;
};


int main(int argc, char const *argv[])
{
    rclcpp::init(argc,argv);

    shared_ptr<LidarExtractor> lidar_extra = std::make_shared<LidarExtractor>();
    lidar_extra->run();

    rclcpp::shutdown();
    return 0;
}
