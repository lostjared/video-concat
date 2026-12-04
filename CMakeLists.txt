cmake_minimum_required(VERSION 3.20)
project(opencv_concat LANGUAGES CXX)

find_package(OpenCV CONFIG REQUIRED COMPONENTS core imgproc videoio)
find_package(MXWrite CONFIG REQUIRED)

add_executable(opencv_concat main.cpp)
target_compile_features(opencv_concat PRIVATE cxx_std_20)
target_include_directories(opencv_concat PRIVATE ${OpenCV_INCLUDE_DIRS})
target_link_libraries(opencv_concat PRIVATE ${OpenCV_LIBS} MXWrite::mxwrite)
