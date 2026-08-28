cmake_minimum_required(VERSION 3.8)
project(data_reader)

if(CMAKE_SYSTEM_PROCESSOR MATCHES "aarch64")
    set(LIB_PATH /usr/local/opensource-aarch64/)
elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "x86")
    set(LIB_PATH /usr/local/opensource-x86_64/)
endif()

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

set(CMAKE_BUILD_TYPE "Debug")
add_definitions(-DROOT_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/\")

set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fexceptions -Wno-dev")
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -DBOOST_MATH_DISABLE_FLOAT128")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O0 -std=c++14 -pthread -Wreturn-type -fexceptions")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wno-unused-variable -Wno-unused-function -Wno-unused-parameter -Wno-deprecated-declarations -Wno-attributes -Wno-dev")

# find dependencies
list(APPEND CMAKE_MODULE_PATH ${PROJECT_SOURCE_DIR}/cmake)
find_package(ament_cmake REQUIRED)
find_package(std_msgs REQUIRED)
find_package(OpenCV REQUIRED)
find_package(PCL REQUIRED)
find_package(Boost REQUIRED COMPONENTS serialization)
find_package(Eigen REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(cv_bridge REQUIRED)
find_package(pcl_conversions REQUIRED)
find_package(msfl_msgs REQUIRED)
find_package(perception_msgs REQUIRED)

INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}
                    include/
                    )
include_directories(${CUDA_INCLUDE_DIRS} BEFORE)
include_directories(${Eigen_INCLUDE_DIRS} BEFORE)
include_directories(${LIB_PATH}/include/boost-1.71.0 BEFORE)
include_directories(${Flann_INCLUDE_DIRS} BEFORE)
include_directories(${OpenCV_INCLUDE_DIRS} BEFORE)
include_directories(${PCL_INCLUDE_DIRS} BEFORE)
include_directories(${VTK_INCLUDE_DIRS} BEFORE)
include_directories(${Boost_INCLUDE_DIRS} BEFORE)

set(DEPEND_LIBRARIES 
    ${OpenCV_LIBRARIES} 
    ${PCL_LIBRARIES}
    ${Boost_LIBRARIES} 
    pcl_conversions
)

add_executable(data_reader_node src/DataReader.cpp)
ament_target_dependencies(data_reader_node rclcpp sensor_msgs std_msgs Boost OpenCV cv_bridge pcl_conversions msfl_msgs perception_msgs)  

add_executable(data_reader_by_timestamp_node src/DataReaderByTime.cpp include/Util.cpp include/Config.cpp)
ament_target_dependencies(data_reader_by_timestamp_node rclcpp sensor_msgs std_msgs Boost OpenCV cv_bridge pcl_conversions msfl_msgs perception_msgs)

add_executable(data_reader3 src/DataReader3.cpp)
ament_target_dependencies(data_reader3 rclcpp sensor_msgs std_msgs Boost OpenCV cv_bridge pcl_conversions msfl_msgs perception_msgs)

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  # the following line skips the linter which checks for copyrights
  # comment the line when a copyright and license is added to all source files
  set(ament_cmake_copyright_FOUND TRUE)
  # the following line skips cpplint (only works in a git repo)
  # comment the line when this package is in a git repo and when
  # a copyright and license is added to all source files
  set(ament_cmake_cpplint_FOUND TRUE)
  ament_lint_auto_find_test_dependencies()
endif()


install(TARGETS data_reader_node
  DESTINATION lib/${PROJECT_NAME}
)

install(TARGETS data_reader_by_timestamp_node
  DESTINATION lib/${PROJECT_NAME}
)

install(TARGETS data_reader3
  DESTINATION lib/${PROJECT_NAME}
)

install(
  DIRECTORY launch
  DESTINATION share/${PROJECT_NAME}
)

ament_package()