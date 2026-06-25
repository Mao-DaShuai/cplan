cmake_minimum_required(VERSION 3.15)
project(cplan VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
    add_compile_options(/utf-8 /permissive-)
endif()

# 查找 src 下所有 .hpp 文件（包括子文件夹）
file(GLOB_RECURSE SOURCE_FILES "src/*.hpp")

add_executable(cplan
    src/main.cpp
    ${SOURCE_FILES}
)

target_include_directories(cplan PRIVATE src)
