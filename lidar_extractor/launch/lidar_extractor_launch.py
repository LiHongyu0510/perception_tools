import os
from launch import LaunchDescription
from launch_ros.actions import Node
from launch.actions import SetEnvironmentVariable  
from launch.substitutions import LaunchConfiguration 
import platform

def generate_launch_description():
    mac_type = platform.machine()
    _3rdlib_name = "opensource-" + mac_type
    print("[INFO]: Launch run platform : ", mac_type)

    # Append LD_LIBRARY_PATH
    os.environ['LD_LIBRARY_PATH'] += ':/usr/local/'+_3rdlib_name+'/lib/DataGather-2.4.3'
    os.environ['LD_LIBRARY_PATH'] += ':/usr/local/'+_3rdlib_name+'/lib/pcl-1.9'

    ld = LaunchDescription()

    data_reader_node = Node(
            package="lidar_extractor",
            executable="lidar_extractor_node",
            name="lidar_extractor_node",
            output="screen",
            emulate_tty=True,
            parameters=[
                {
                    "data_path": "/home/lucas/test_data/PB/20240702_1535/perception/record/lidar_blind",
                    "output_path": "",   
                    "output_type": "bin",   # "pcd" or "bin"
                }
            ]
    )
    ld.add_action(data_reader_node)

    return ld
