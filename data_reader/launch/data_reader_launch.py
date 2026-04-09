import os
from launch import LaunchDescription
from launch_ros.actions import Node
from launch.actions import SetEnvironmentVariable  
from launch.substitutions import LaunchConfiguration 

def generate_launch_description():
    ld = LaunchDescription()
    data_reader_node = Node(
        package="data_reader",
        executable="data_reader_node",
        name="data_reader_node",
        output="screen",
        emulate_tty=True,
        parameters=[
            {}
        ]
    )
    ld.add_action(data_reader_node)

    return ld
