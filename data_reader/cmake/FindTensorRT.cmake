
include(FindPackageHandleStandardArgs)
unset(TENSORRT_FOUND)
set(TensorRT-VERSION x86_64-linux-gnu)

find_path(TensorRT_INCLUDE_DIR NAMES NvInfer.h PATHS /usr/include/${TensorRT-VERSION} NO_DEFAULT_PATH)

#customize lib libnvonnxparser_plugin  nvonnxparser.so nvonnxparser_runtime.so
find_library(NVINFER NAMES nvinfer PATHS /usr/lib/${TensorRT-VERSION} NO_DEFAULT_PATH)
find_library(NVINFER_PLUGIN NAMES nvinfer_plugin PATHS /usr/lib/${TensorRT-VERSION} NO_DEFAULT_PATH)
find_library(NVPARSERS NAMES nvparsers PATHS /usr/lib/${TensorRT-VERSION} NO_DEFAULT_PATH)
find_library(NVONNXPARSER NAMES nvonnxparser PATHS /usr/lib/${TensorRT-VERSION} NO_DEFAULT_PATH)
find_library(NVONNXPARSER_RUNTIME NAMES nvonnxparser_runtime PATHS /usr/lib/${TensorRT-VERSION} NO_DEFAULT_PATH)
# set TENSORRT_FOUND
find_package_handle_standard_args(TensorRT DEFAULT_MSG TensorRT_INCLUDE_DIR NVINFER NVINFER_PLUGIN NVPARSERS NVONNXPARSER)

# set external variables for usage in CMakeLists.txt
#${SEGMENT} ${UTILS}  ${TRT_LOGING} ${TRT_ALLOCATOR} ${TRT_PLUGIN}
if (TENSORRT_FOUND)
    # set(TensorRT_LIBRARIES ${NVINFER} ${NVINFER_PLUGIN} ${NVPARSERS} ${NVONNXPARSER_STATIC} ${NVONNXPARSER_RUNTIME})
    set(TensorRT_LIBRARIES ${NVINFER} ${NVINFER_PLUGIN} ${NVPARSERS} ${NVONNXPARSER})
    set(TensorRT_INCLUDE_DIRS ${TensorRT_INCLUDE_DIR})
endif (TENSORRT_FOUND)

mark_as_advanced(TensorRT_INCLUDE_DIR NVINFER NVINFER_PLUGIN NVPARSERS NVONNXPARSER)






