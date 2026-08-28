usage="usage:\n
   1.首先在perception_projects目录下，确保sensor_decode/lidar_decode被正确编译及安装, 可以正确的source install/setup.bash
   2.执行如下命令（注意当前路径一定满足条件1），其中第一个参数为测试回传的压缩文件，执行一段时间后，会在tar文件原地址生成所需文件（record内文件都被解析，包含bin和jpeg）
  ./src/data_tool/decompression_data.sh /home/lucas/test_data/PC/fetch_logs_***.tar.gz  \n\n

"

exe_path=$(pwd)
# echo ${exe_path}

source install/setup.bash

tar_path=$1
root_path=$(dirname "$1")
no_suffix_filename=$(basename "$1" .tar.gz)
echo ${tar_path}
echo ${root_path}
echo ${no_suffix_filename}

tar -xzvf ${tar_path} -C ${root_path}
root_path+=/${no_suffix_filename}
echo ${root_path}

# 判断目录是否存在
if ! [ -d "${root_path}" ]; then
    mkdir -p ${root_path}
    new_dir="${root_path}_YK-T"
    if [ -d "${new_dir}" ]; then
        # 移动 new_dir 中的所有文件到 root_path
        mv "${new_dir}"/* "${root_path}/"
        rmdir "${new_dir}" 2>/dev/null || echo "Directory ${new_dir} is not empty."
    fi 
fi

cd "${root_path}"

if test -f "perception.tar"; then
    tar -xzvf perception.tar 
    tar -xzvf record.tar
fi

echo $(pwd)
mv ./perception/perception/data ./perception/
mv ./record ./perception/
cd ./perception/record/
mkdir lidar
mv ./lidar_blind/* ./lidar/
mv ./lidar_main/msop/* ./lidar/

cd ${exe_path}

echo $(pwd)
ros2 run lidar_decode lidar_decode ${root_path}/perception/record/lidar ${root_path}/perception/record
python3 ./sensor_decode/h265_decode/h265_decode_perception.py ${root_path}/perception/record/video   ${root_path}/perception/record/jpeg
