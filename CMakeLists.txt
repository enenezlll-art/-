cmake_minimum_required(VERSION 3.22.1)
project(xiangqi_jni LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

get_filename_component(PROJECT_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../../../.." ABSOLUTE)
set(ENGINE_DIR "${PROJECT_ROOT}/engine")
add_library(xiangqi_jni SHARED
    native-lib.cpp
    "${ENGINE_DIR}/xiangqi_core.cpp"
    "${ENGINE_DIR}/search.cpp"
    "${ENGINE_DIR}/mate_search.cpp"
    "${ENGINE_DIR}/knowledge_base.cpp")
target_include_directories(xiangqi_jni PRIVATE "${ENGINE_DIR}")
target_compile_options(xiangqi_jni PRIVATE -Wall -Wextra -Wpedantic)
find_library(log-lib log)
target_link_libraries(xiangqi_jni PRIVATE ${log-lib})
