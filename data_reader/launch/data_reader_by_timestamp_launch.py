import os
from launch import LaunchDescription
from launch_ros.actions import Node
from launch.actions import SetEnvironmentVariable, DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration 


def generate_launch_description():
    ld = LaunchDescription()

        # 定义外部参数 data_path
    data_path_arg = DeclareLaunchArgument(
        'data_path',
        # default_value='/home/docker/workspace/pull_data/fetch_log_20251202180800_20251202181200_LAAAZADD3S1001035_YK-T_2.0.1/',   # 默认 data_path 参数
        default_value='/home/docker/workspace/lowobstacle/fetch_log_20251203155800_20251203155920_LCT125PS100000309_AC-S_2.0.1/',   # 默认 data_path 参数
        description='Path to the data directory'
    )

    start_frame_arg = DeclareLaunchArgument(
        'frame',
        default_value='0',   # 默认 start_frame 参数
        description='the start frame'
    )

    start_timestamp_arg = DeclareLaunchArgument(
        'timestamp',
        default_value='0',   # 默认 start_timestamp 参数
        description='the start timestamp'
    )
    
    play_type_arg = DeclareLaunchArgument(
        'play_type',
        default_value='0',   # 默认 play_type 参数
        description='the play type'
    )
    display_camera_index_arg = DeclareLaunchArgument(
        'display_camera_index',
        default_value='1',   # 默认显示 center_front 相机
        description='the camera index to display in popup window'
    )
    data_path = LaunchConfiguration('data_path')
    start_frame = LaunchConfiguration('frame')
    start_timestamp = LaunchConfiguration('timestamp')
    play_type = LaunchConfiguration('play_type')
    display_camera_index = LaunchConfiguration('display_camera_index')
    ld.add_action(data_path_arg)
    ld.add_action(start_frame_arg)
    ld.add_action(start_timestamp_arg)
    ld.add_action(play_type_arg)
    ld.add_action(display_camera_index_arg)
    data_reader_node = Node(
            package="data_reader",
            executable="data_reader_by_timestamp_node",
            name="data_reader_by_timestamp_node",
            output="screen",
            emulate_tty=True,
            parameters=[
                {
                    "data_path": data_path,
                    "start_frame": start_frame,
                    "start_timestamp": start_timestamp,
                    "freq": 200,
                    "single_mode": False,
                    "sync_play": True,      # 启用时，按q键同步播放，其他键连续播放
                    "play_type": play_type, # 1 -> 垃圾检测关联数据；
                                            # 2 -> 图像测试（data_path对应图像文件夹目录）；
                                            # 3 -> 2D模型评测（将测试集的coco_annotations.json文件放到对应图像目录中，data_path输入该json文件路径)；
                                            # 4 -> 3D模型评测（将测试集的coco_annotations.json文件放到对应点云目录中，data_path输入该json文件路径)；
                                            # 其它->multifusion关联数据
                    "append_channels": True,  # 是否读取序列化文件中图像通道之外的额外图像通道
                    "display_camera_index": display_camera_index,  # 要在弹窗中显示的相机索引
                        # 0: center_left
                        # 1: center_front
                        # 2: center_right
                        # 3: surrounding_left
                        # 4: surrounding_front
                        # 5: surrounding_right
                        # 6: surrounding_back
                    

                }
            ]
    )
    ld.add_action(data_reader_node)


    return ld
