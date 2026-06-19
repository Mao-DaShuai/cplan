if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
    add_compile_options(/utf-8)
endif()
cmake_minimum_required(VERSION 3.15)
project(cplan VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(cplan
    src/main.cpp
    src/commands/new.hpp
    src/commands/build.hpp
    src/commands/run.hpp
    src/commands/clean.hpp
    src/commands/parse.hpp
    src/commands/update.hpp
    src/commands/command.hpp
    src/utils/generator.hpp
    src/utils/dep_scanner.hpp
    src/utils/lib_detector.hpp
    src/utils/cmake_updater.hpp
    src/templates/cmake.hpp
    src/templates/main_c.hpp
    src/templates/main_cpp.hpp
)

target_include_directories(cplan PRIVATE src)
