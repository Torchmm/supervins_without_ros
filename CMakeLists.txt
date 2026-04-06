cmake_minimum_required(VERSION 3.14)
project(SuperVINS LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Cross-platform compiler flags
if(MSVC)
    add_compile_options(/W3 /utf-8 /Zc:preprocessor)
    add_definitions(-DNOMINMAX -D_USE_MATH_DEFINES -DGLOG_NO_ABBREVIATED_SEVERITIES -DWIN32_LEAN_AND_MEAN)
    add_compile_options(/wd5105)  # 抑制C5105警告
else()
    add_compile_options(-Wall -Wextra -O3)
endif()

# ============================================================
# Dependencies - Use pre-compiled libraries from C:\ThirdParty
# ============================================================

if(WIN32)
    # Windows: Use C:\ThirdParty pre-compiled libraries
    set(THIRD_PARTY_DIR "C:/ThirdParty")
    
    # Eigen3
    set(EIGEN3_INCLUDE_DIR "${THIRD_PARTY_DIR}/Eigen3_3.4.0/include/eigen3")
    if(NOT EXISTS "${EIGEN3_INCLUDE_DIR}/Eigen")
        message(FATAL_ERROR "Eigen3 not found at: ${EIGEN3_INCLUDE_DIR}")
    endif()
    message(STATUS "Eigen3: ${EIGEN3_INCLUDE_DIR}")
    
    # OpenCV 4.6.0 (VS2019) - Manually configure
    set(OpenCV_DIR "${THIRD_PARTY_DIR}/opencv4.6.0+vs2019/opencv4.6.0+vs2019/install")
    set(OpenCV_INCLUDE_DIRS "${OpenCV_DIR}/include")
    set(OpenCV_LIB_DIR "${OpenCV_DIR}/lib")
    set(OpenCV_BIN_DIR "${OpenCV_DIR}/bin")
    set(OpenCV_VERSION "4.6.0")
    set(OpenCV_FOUND TRUE)
    
    # 手动指定需要的OpenCV库
    set(OpenCV_LIBS
        "${OpenCV_LIB_DIR}/opencv_world460.lib"
    )
    
    if(NOT EXISTS "${OpenCV_INCLUDE_DIRS}/opencv2/core.hpp")
        message(FATAL_ERROR "OpenCV headers not found at: ${OpenCV_INCLUDE_DIRS}")
    endif()
    if(NOT EXISTS "${OpenCV_LIBS}")
        message(FATAL_ERROR "OpenCV library not found at: ${OpenCV_LIBS}")
    endif()
    message(STATUS "OpenCV: ${OpenCV_VERSION}")
    message(STATUS "OpenCV Include: ${OpenCV_INCLUDE_DIRS}")
    message(STATUS "OpenCV Lib: ${OpenCV_LIBS}")
    
    # Ceres 2.1.0
    set(CERES_INCLUDE_DIR "${THIRD_PARTY_DIR}/Ceres2.1.0_nocuda_nosparse/include")
    set(CERES_LIB "${THIRD_PARTY_DIR}/Ceres2.1.0_nocuda_nosparse/lib/ceres.lib")
    
    # Ceres依赖
    set(GFLAGS_INCLUDE_DIR "${THIRD_PARTY_DIR}/gflags/include")
    set(GLOG_INCLUDE_DIR "${THIRD_PARTY_DIR}/glog/include")
    
    if(NOT EXISTS "${CERES_LIB}")
        message(FATAL_ERROR "Ceres library not found at: ${CERES_LIB}")
    endif()
    message(STATUS "Ceres: ${CERES_INCLUDE_DIR}")
    
    set(CERES_INCLUDE_DIRS ${CERES_INCLUDE_DIR} ${GFLAGS_INCLUDE_DIR} ${GLOG_INCLUDE_DIR})
    set(CERES_LIBRARIES ${CERES_LIB})
else()
    # Linux: Use system package manager
    find_package(Eigen3 REQUIRED)
    find_package(OpenCV REQUIRED COMPONENTS core imgproc calib3d highgui)
    find_package(Ceres REQUIRED)
endif()

find_package(Threads REQUIRED)

# ONNX Runtime
if(NOT ONNXRUNTIME_ROOTDIR)
    set(ONNXRUNTIME_ROOTDIR $ENV{ONNXRUNTIME_ROOTDIR})
endif()
if(NOT ONNXRUNTIME_ROOTDIR)
    message(FATAL_ERROR "Please set ONNXRUNTIME_ROOTDIR via -DONNXRUNTIME_ROOTDIR=<path> or environment variable")
endif()

message(STATUS "ONNX Runtime: ${ONNXRUNTIME_ROOTDIR}")

# ============================================================
# Camera Models Library
# ============================================================
add_library(camera_models STATIC
    src/camera_models/camera_models/Camera.cc
    src/camera_models/camera_models/CameraFactory.cc
    src/camera_models/camera_models/CostFunctionFactory.cc
    src/camera_models/camera_models/PinholeCamera.cc
    src/camera_models/camera_models/PinholeFullCamera.cc
    src/camera_models/camera_models/CataCamera.cc
    src/camera_models/camera_models/EquidistantCamera.cc
    src/camera_models/camera_models/ScaramuzzaCamera.cc
    src/camera_models/calib/CameraCalibration.cc
    src/camera_models/chessboard/Chessboard.cc
    src/camera_models/gpl/gpl.cc
    src/camera_models/gpl/EigenQuaternionParameterization.cc
    src/camera_models/sparse_graph/Transform.cc
)

target_include_directories(camera_models PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/include/supervins
    ${CMAKE_CURRENT_SOURCE_DIR}/src/camera_models/include
    ${EIGEN3_INCLUDE_DIR}
    ${OpenCV_INCLUDE_DIRS}
    ${CERES_INCLUDE_DIRS}
)

target_link_libraries(camera_models
    ${OpenCV_LIBS}
    ${CERES_LIBRARIES}
)

# ============================================================
# Logging Library
# ============================================================
add_library(supervins_logging STATIC
    src/logging/logger.cpp
)

target_include_directories(supervins_logging PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# ============================================================
# I/O Library
# ============================================================
add_library(supervins_io STATIC
    src/io/config_loader.cpp
)

target_include_directories(supervins_io PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${EIGEN3_INCLUDE_DIR}
    ${OpenCV_INCLUDE_DIRS}
)

target_link_libraries(supervins_io
    ${OpenCV_LIBS}
    supervins_logging
)

# ============================================================
# SuperVINS Core Library
# ============================================================
add_library(supervins_core STATIC
    src/estimator/parameters.cpp
    src/estimator/estimator.cpp
    src/estimator/feature_manager.cpp
    src/factor/pose_local_parameterization.cpp
    src/factor/projectionTwoFrameOneCamFactor.cpp
    src/factor/projectionTwoFrameTwoCamFactor.cpp
    src/factor/projectionOneFrameTwoCamFactor.cpp
    src/factor/marginalization_factor.cpp
    src/utility/utility.cpp
    src/initial/solve_5pts.cpp
    src/initial/initial_aligment.cpp
    src/initial/initial_sfm.cpp
    src/initial/initial_ex_rotation.cpp
    src/feature_tracker/feature_tracker.cpp
    src/feature_tracker/feature_tracker_dpl.cpp
    src/feature_tracker/extractor_matcher_dpl.cpp
    src/feature_tracker/transform_dpl.cpp
)

target_include_directories(supervins_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${EIGEN3_INCLUDE_DIR}
    ${OpenCV_INCLUDE_DIRS}
    ${CERES_INCLUDE_DIRS}
    ${ONNXRUNTIME_ROOTDIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src/feature_tracker/ort_include/
)

target_link_libraries(supervins_core
    camera_models
    supervins_logging
    supervins_io
    ${OpenCV_LIBS}
    ${CERES_LIBRARIES}
    Threads::Threads
)

# Link glog (required by Ceres)
if(MSVC)
    target_link_libraries(supervins_core "${THIRD_PARTY_DIR}/glog/lib/glog.lib")
else()
    find_library(GLOG_LIB glog)
    if(GLOG_LIB)
        target_link_libraries(supervins_core ${GLOG_LIB})
    endif()
endif()

# Link ONNX Runtime
if(MSVC)
    target_link_libraries(supervins_core "${THIRD_PARTY_DIR}/onnxruntime-win-x64-gpu-1.16.3/lib/onnxruntime.lib")
else()
    target_link_libraries(supervins_core "${ONNXRUNTIME_ROOTDIR}/lib/libonnxruntime.so")
endif()

# ============================================================
# DBoW3 Library (for loop closure detection)
# ============================================================
add_library(supervins_dbow3 STATIC
    src/loop_fusion/ThirdParty/DBoW3/src/BowVector.cpp
    src/loop_fusion/ThirdParty/DBoW3/src/Database.cpp
    src/loop_fusion/ThirdParty/DBoW3/src/DescManip.cpp
    src/loop_fusion/ThirdParty/DBoW3/src/FeatureVector.cpp
    src/loop_fusion/ThirdParty/DBoW3/src/QueryResults.cpp
    src/loop_fusion/ThirdParty/DBoW3/src/quicklz.c
    src/loop_fusion/ThirdParty/DBoW3/src/ScoringObject.cpp
    src/loop_fusion/ThirdParty/DBoW3/src/Vocabulary.cpp
)

target_include_directories(supervins_dbow3 PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/loop_fusion/ThirdParty/DBoW3/src
    ${OpenCV_INCLUDE_DIRS}
)

target_link_libraries(supervins_dbow3
    ${OpenCV_LIBS}
)

# ============================================================
# Loop Fusion Library (Loop Closure Detection & Pose Graph Optimization)
# Temporarily disabled - needs fixing for Windows/standalone build
# ============================================================
# add_library(supervins_loop_fusion STATIC
#     src/loop_fusion/keyframe.cpp
#     src/loop_fusion/pose_graph.cpp
# )
#
# target_include_directories(supervins_loop_fusion PUBLIC
#     ${CMAKE_CURRENT_SOURCE_DIR}/include
#     ${CMAKE_CURRENT_SOURCE_DIR}/src
#     ${CMAKE_CURRENT_SOURCE_DIR}/src/loop_fusion
#     ${CMAKE_CURRENT_SOURCE_DIR}/src/loop_fusion/ThirdParty
#     ${EIGEN3_INCLUDE_DIR}
#     ${OpenCV_INCLUDE_DIRS}
#     ${CERES_INCLUDE_DIRS}
#     ${ONNXRUNTIME_ROOTDIR}/include
# )
#
# target_link_libraries(supervins_loop_fusion
#     supervins_core
#     supervins_dbow3
#     camera_models
#     ${OpenCV_LIBS}
#     ${CERES_LIBRARIES}
# )

# ============================================================
# Main Executable
# ============================================================
add_executable(supervins src/main.cpp)

target_link_libraries(supervins
    supervins_core
    supervins_io
    supervins_logging
)

# ============================================================
# Installation (optional)
# ============================================================
install(TARGETS supervins
    RUNTIME DESTINATION bin
)

install(DIRECTORY config/
    DESTINATION share/supervins/config
)

message(STATUS "")
message(STATUS "SuperVINS Configuration Summary:")
message(STATUS "  Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "  C++ standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "  Eigen3: ${EIGEN3_INCLUDE_DIRS}")
message(STATUS "  OpenCV: ${OpenCV_VERSION}")
message(STATUS "  Ceres: ${CERES_VERSION}")
message(STATUS "  ONNX Runtime: ${ONNXRUNTIME_ROOTDIR}")
message(STATUS "")
