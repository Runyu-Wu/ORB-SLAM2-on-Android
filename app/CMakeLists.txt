# For more information about using CMake with Android Studio, read the
# documentation: https://d.android.com/studio/projects/add-native-code.html

# Sets the minimum version of CMake required to build the native library.

cmake_minimum_required(VERSION 3.4.1)
project(ORBSLAM2)

SET(CMAKE_BUILD_TYPE Release)

#SET(CMAKE_BUILD_TYPE Debug)

include(CheckCXXCompilerFlag)
CHECK_CXX_COMPILER_FLAG("-std=c++11" COMPILER_SUPPORTS_CXX11)
CHECK_CXX_COMPILER_FLAG("-std=c++0x" COMPILER_SUPPORTS_CXX0X)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++11 -fopenmp")

find_library( # Sets the name of the path variable.
              log-lib

              # Specifies the name of the NDK library that
              # you want CMake to locate.
              log )

# Find OpenGL ES libraries for 3D visualization
find_library(GLESv2_LIB GLESv2)
find_library(EGL_LIB EGL)

# Disable Pangolin for now to avoid compilation issues
add_definitions(-DNO_PANGOLIN)

# Specifies libraries CMake should link to your target library. You
# can link multiple libraries, such as libraries you define in this
# build script, prebuilt third-party libraries, or system libraries.



include_directories(
${PROJECT_SOURCE_DIR}/src/main/cpp
${PROJECT_SOURCE_DIR}/src/main/cpp/ORB/include
${PROJECT_SOURCE_DIR}/src/main/cpp/ORB/
${PROJECT_SOURCE_DIR}/src/main/cpp/Eigen/
${PROJECT_SOURCE_DIR}/src/main/cpp/Eigen/src
)


ADD_LIBRARY(g2o
        src/main/cpp/ORB/Thirdparty/g2o/g2o/types/types_sba.h
        src/main/cpp/ORB/Thirdparty/g2o/g2o/types/types_six_dof_expmap.h
        src/main/cpp/ORB/Thirdparty/g2o/g2o/types/types_sba.cpp
        src/main/cpp/ORB/Thirdparty/g2o/g2o/types/types_six_dof_expmap.cpp
        src/main/cpp/ORB/Thirdparty/g2o/g2o/types/types_seven_dof_expmap.cpp
        src/main/cpp/ORB/Thirdparty/g2o/g2o/types/types_seven_dof_expmap.h
        src/main/cpp/ORB/Thirdparty/g2o/g2o/types/se3quat.h
        src/main/cpp/ORB/Thirdparty/g2o/g2o/types/se3_ops.h
        src/main/cpp/ORB/Thirdparty/g2o/g2o/types/se3_ops.hpp
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/base_edge.h
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/base_binary_edge.h
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/hyper_graph_action.cpp
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/base_binary_edge.hpp
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/hyper_graph_action.h
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/base_multi_edge.h
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/hyper_graph.cpp
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/base_multi_edge.hpp
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/hyper_graph.h
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/base_unary_edge.h
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/linear_solver.h
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/base_unary_edge.hpp
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/marginal_covariance_cholesky.cpp
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/base_vertex.h
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/marginal_covariance_cholesky.h
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/base_vertex.hpp
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/matrix_structure.cpp
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/batch_stats.cpp
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/matrix_structure.h
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/batch_stats.h
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/openmp_mutex.h
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/block_solver.h
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/block_solver.hpp
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/parameter.cpp
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/parameter.h
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/cache.cpp
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/cache.h
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/optimizable_graph.cpp
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/optimizable_graph.h
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/solver.cpp
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/solver.h
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/creators.h
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/optimization_algorithm_factory.cpp
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/estimate_propagator.cpp
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/optimization_algorithm_factory.h
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/estimate_propagator.h
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/factory.cpp
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/optimization_algorithm_property.h
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/factory.h
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/sparse_block_matrix.h
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/sparse_optimizer.cpp
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/sparse_block_matrix.hpp
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/sparse_optimizer.h
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/hyper_dijkstra.cpp
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/hyper_dijkstra.h
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/parameter_container.cpp
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/parameter_container.h
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/optimization_algorithm.cpp
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/optimization_algorithm.h
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/optimization_algorithm_with_hessian.cpp
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/optimization_algorithm_with_hessian.h
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/optimization_algorithm_levenberg.cpp
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/optimization_algorithm_levenberg.h
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/jacobian_workspace.cpp
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/jacobian_workspace.h
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/robust_kernel.cpp
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/robust_kernel.h
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/robust_kernel_factory.cpp
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/robust_kernel_factory.h
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/robust_kernel_impl.cpp
        src/main/cpp/ORB/Thirdparty/g2o/g2o/core/robust_kernel_impl.h
        src/main/cpp/ORB/Thirdparty/g2o/g2o/stuff/string_tools.h
        src/main/cpp/ORB/Thirdparty/g2o/g2o/stuff/color_macros.h
        src/main/cpp/ORB/Thirdparty/g2o/g2o/stuff/macros.h
        src/main/cpp/ORB/Thirdparty/g2o/g2o/stuff/timeutil.cpp
        src/main/cpp/ORB/Thirdparty/g2o/g2o/stuff/misc.h
        src/main/cpp/ORB/Thirdparty/g2o/g2o/stuff/timeutil.h
        src/main/cpp/ORB/Thirdparty/g2o/g2o/stuff/os_specific.c
        src/main/cpp/ORB/Thirdparty/g2o/g2o/stuff/os_specific.h
        src/main/cpp/ORB/Thirdparty/g2o/g2o/stuff/string_tools.cpp
        src/main/cpp/ORB/Thirdparty/g2o/g2o/stuff/property.cpp
        src/main/cpp/ORB/Thirdparty/g2o/g2o/stuff/property.h
        )
ADD_LIBRARY(DBoW2
src/main/cpp/ORB/Thirdparty/DBoW2/DBoW2/BowVector.h
src/main/cpp/ORB/Thirdparty/DBoW2/DBoW2/FORB.h
src/main/cpp/ORB/Thirdparty/DBoW2/DBoW2/FClass.h
src/main/cpp/ORB/Thirdparty/DBoW2/DBoW2/FeatureVector.h
src/main/cpp/ORB/Thirdparty/DBoW2/DBoW2/ScoringObject.h
src/main/cpp/ORB/Thirdparty/DBoW2/DBoW2/TemplatedVocabulary.h
src/main/cpp/ORB/Thirdparty/DBoW2/DUtils/Random.h
src/main/cpp/ORB/Thirdparty/DBoW2/DUtils/Timestamp.h
src/main/cpp/ORB/Thirdparty/DBoW2/DBoW2/BowVector.cpp
src/main/cpp/ORB/Thirdparty/DBoW2/DBoW2/FORB.cpp
src/main/cpp/ORB/Thirdparty/DBoW2/DBoW2/FeatureVector.cpp
src/main/cpp/ORB/Thirdparty/DBoW2/DBoW2/ScoringObject.cpp
src/main/cpp/ORB/Thirdparty/DBoW2/DUtils/Random.cpp
src/main/cpp/ORB/Thirdparty/DBoW2/DUtils/Timestamp.cpp
    )
add_library(ORBSLAM2
    src/main/cpp/ORB/src/System.cc
    src/main/cpp/ORB/src/Tracking.cc
    src/main/cpp/ORB/src/LocalMapping.cc
    src/main/cpp/ORB/src/LoopClosing.cc
    src/main/cpp/ORB/src/ORBextractor.cc
    src/main/cpp/ORB/src/ORBmatcher.cc
    src/main/cpp/ORB/src/FrameDrawer.cc
    src/main/cpp/ORB/src/Converter.cc
    src/main/cpp/ORB/src/MapPoint.cc
    src/main/cpp/ORB/src/KeyFrame.cc
    src/main/cpp/ORB/src/Map.cc
    src/main/cpp/ORB/src/Optimizer.cc
    src/main/cpp/ORB/src/PnPsolver.cc
    src/main/cpp/ORB/src/Frame.cc
    src/main/cpp/ORB/src/KeyFrameDatabase.cc
    src/main/cpp/ORB/src/Sim3Solver.cc
    src/main/cpp/ORB/src/Initializer.cc
    #src/main/cpp/ORB/src/Viewer.cc
)

add_library( native-lib
        SHARED
        src/main/cpp/native-lib.cpp
        src/main/cpp/Plane.cpp
        src/main/cpp/pangolin_viewer_simple_fixed.cpp
        src/main/cpp/grid_map_generator.cpp
)

target_link_libraries(ORBSLAM2
                        DBoW2
                        g2o)

# Set the location of the OpenCV 3.2.0 builts
# (STL type: c++_static, Android ABI: arm64-v8a, release and debug modes)
# OpenCV 3.2.0 prebuilts for Android with LLVM C++ runtime available for download
# on: https://github.com/maximaging/opencv-3.2.0-android-prebuilts.git
#set(OpenCV_DIR /home/dev/workspace/repositories/opencv-3.2.0-android-prebuilts.git/opencv-3.2.0-android-25-arm64-v8a/${CMAKE_BUILD_TYPE})
#set(OpenCV_DIR /home/leador/opencv-4.5.3/OpenCV-android-sdk/sdk/native/jni/abi-arm64-v8a)
# set(OpenCV_DIR ${PROJECT_SOURCE_DIR}/../openCVLibrary320/src/main/jni)
# 不再使用硬编码的 Windows 盘符路径；改为自动探测本仓库中已解压的 OpenCV Android SDK。

# 允许通过 -DOpenCV_DIR=... 外部传入（例如在 Gradle externalNativeBuild.cmake.arguments 中添加）。
if(NOT OpenCV_DIR)
    # 项目结构：
    #   g:/opencv-4.9.0-android-sdk/...
    #   g:/opencv-3.4.15-android-sdk/...
    #   g:/ORB-SLAM2-based-AR-on-Android-master/app (PROJECT_SOURCE_DIR)
    # 所以从 app 目录到新版 SDK 的相对路径是 ../../opencv-4.9.0-android-sdk/...

    # 同时也保留上一版写法（假设有人把 opencv-* 目录挪进了项目根）。
    set(_CANDIDATE_PATHS
        "${PROJECT_SOURCE_DIR}/../opencv-4.9.0-android-sdk/OpenCV-android-sdk/sdk/native/jni"
        "${PROJECT_SOURCE_DIR}/../opencv-3.4.15-android-sdk/OpenCV-android-sdk/sdk/native/jni"
        "${PROJECT_SOURCE_DIR}/../../opencv-4.9.0-android-sdk/OpenCV-android-sdk/sdk/native/jni"
        "${PROJECT_SOURCE_DIR}/../../opencv-3.4.15-android-sdk/OpenCV-android-sdk/sdk/native/jni"
    )

    foreach(_p IN LISTS _CANDIDATE_PATHS)
        if(EXISTS "${_p}/OpenCVConfig.cmake")
            set(OpenCV_DIR "${_p}" CACHE PATH "Auto-detected OpenCV Android SDK path" FORCE)
            break()
        endif()
    endforeach()

    if(NOT OpenCV_DIR)
        message(WARNING "未找到可用的 OpenCV Android SDK。请手动指定 -DOpenCV_DIR=路径 到包含 OpenCVConfig.cmake 的 jni 目录。")
    endif()
endif()

if(OpenCV_DIR)
    message(STATUS "Using OpenCV_DIR='${OpenCV_DIR}'")
endif()

# Retrieve OpenCV_INCLUDE_DIRS and OpenCV_LIBS variables from OpenCVConfig.cmake
find_package(OpenCV REQUIRED)

message(STATUS "Configured OpenCV include directories: ${OpenCV_INCLUDE_DIRS}")

include_directories(${OpenCV_INCLUDE_DIRS})

message(STATUS "Configured OpenCV libraries: ${OpenCV_LIBS}")

target_link_libraries( # Specifies the target library.
                       native-lib

                       # Links the target library to the log library
                       # included in the NDK.
                       ${log-lib}
                       ORBSLAM2

                       # Links the target library to opencv static libs
                       ${OpenCV_LIBS}
                       
                       # OpenGL ES libraries for 3D visualization
                       ${GLESv2_LIB}
                       ${EGL_LIB})
