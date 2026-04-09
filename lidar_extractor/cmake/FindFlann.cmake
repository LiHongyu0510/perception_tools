# include(FindPackageHandleStandardArgs)
# unset(FLANN_FOUND)
# set(FLANN-VERSION flann-1.9.1)

# message("=====FLANN-VERSION: " ${FLANN-VERSION})
# find_path(Flann_ROOT_DIR NAMES flann PATHS /usr/include NO_DEFAULT_PATH)
# find_path(Flann_INCLUDE_DIR NAMES flann.h PATHS /usr/include/flann NO_DEFAULT_PATH)
# find_library(FLANN_CUDA NAMES flann_s PATHS /usr/lib/x86_64-linux-gnu/ NO_DEFAULT_PATH)
# message("=====Flann_ROOT_DIR: " ${Flann_ROOT_DIR})

# # set FLANN_FOUND
# find_package_handle_standard_args(Flann DEFAULT_MSG  Flann_INCLUDE_DIR Flann_ROOT_DIR FLANN_CUDA)

# if(FLANN_FOUND)
#     set(Flann_INCLUDE_DIRS ${Flann_INCLUDE_DIR} ${Flann_ROOT_DIR})
#     set(Flann_LIBRARIES ${FLANN_CUDA})
# endif(FLANN_FOUND)



# include(FindPackageHandleStandardArgs)
# unset(FLANN_FOUND)
# set(FLANN-VERSION flann-1.9.1)

# message("=====FLANN-VERSION: " ${FLANN-VERSION})
# find_path(Flann_ROOT_DIR NAMES flann PATHS /workspaces/envs/include/${FLANN-VERSION} NO_DEFAULT_PATH)
# find_path(Flann_INCLUDE_DIR NAMES flann.h PATHS /workspaces/envs/include/flann NO_DEFAULT_PATH)
# find_library(FLANN_CUDA NAMES flann_s PATHS workspaces/envs/lib/${FLANN-VERSION} NO_DEFAULT_PATH)
# message("=====Flann_ROOT_DIR: " ${Flann_ROOT_DIR})

# # set FLANN_FOUND
# find_package_handle_standard_args(Flann DEFAULT_MSG  Flann_INCLUDE_DIR Flann_ROOT_DIR FLANN_CUDA)

# if(FLANN_FOUND)
#     set(Flann_INCLUDE_DIRS ${Flann_INCLUDE_DIR} ${Flann_ROOT_DIR})
#     set(Flann_LIBRARIES ${FLANN_CUDA})
# endif(FLANN_FOUND)


include(FindPackageHandleStandardArgs)
unset(FLANN_FOUND)
set(FLANN-VERSION flann-1.9.1)

find_path(Flann_ROOT_DIR NAMES flann PATHS ${LIB_PATH}/include/${FLANN-VERSION} NO_DEFAULT_PATH)
find_path(Flann_INCLUDE_DIR NAMES flann.h PATHS ${LIB_PATH}/include/${FLANN-VERSION}/flann NO_DEFAULT_PATH)
find_library(FLANN_CUDA NAMES flann_cuda_s PATHS ${LIB_PATH}/lib/${FLANN-VERSION} NO_DEFAULT_PATH)

# set FLANN_FOUND
find_package_handle_standard_args(Flann DEFAULT_MSG  Flann_INCLUDE_DIR Flann_ROOT_DIR FLANN_CUDA)

if(FLANN_FOUND)
    set(Flann_INCLUDE_DIRS ${Flann_INCLUDE_DIR} ${Flann_ROOT_DIR})
    set(Flann_LIBRARIES ${FLANN_CUDA})
endif(FLANN_FOUND)