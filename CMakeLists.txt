# 顶层 CMakeLists：遍历所有课，每课一个独立子项目。
# 这样 14 课互不干扰，单课失败不影响别人编译。
cmake_minimum_required(VERSION 3.20)
project(cpp-grpc-learn CXX)

# 全仓 C++20。课表里第 09 / 14 课会用到 coroutine/concept。
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 让所有课都能 include 本仓库的 cmake/ 模块
list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake")
include(grpc_helpers)

# 自动发现 lessons/ 下的所有子目录（每课一个 add_subdirectory）
file(GLOB LESSON_DIRS RELATIVE ${CMAKE_SOURCE_DIR}/lessons ${CMAKE_SOURCE_DIR}/lessons/*)
foreach(L ${LESSON_DIRS})
    if(IS_DIRECTORY ${CMAKE_SOURCE_DIR}/lessons/${L})
        if(EXISTS ${CMAKE_SOURCE_DIR}/lessons/${L}/CMakeLists.txt)
            add_subdirectory(lessons/${L})
        endif()
    endif()
endforeach()
