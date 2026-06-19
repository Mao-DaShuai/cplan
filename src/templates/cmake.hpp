#pragma once
#include <string_view>

namespace cplan::templates {

constexpr std::string_view CMAKELISTS_TEMPLATE = R"CM(cmake_minimum_required(VERSION 3.15)
project({{PROJECT_NAME}} VERSION 0.1.0 LANGUAGES {{LANG}})

# === C/C++ Standard ===
set(CMAKE_{{LANG}}_STANDARD {{STANDARD}})
set(CMAKE_{{LANG}}_STANDARD_REQUIRED ON)
set(CMAKE_{{LANG}}_EXTENSIONS OFF)

# === Build Type (default Debug) ===
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")

# === User Optimization Override (set via cplan build --O<level>) ===
set(USER_OPT_LEVEL "" CACHE STRING "Override compiler optimization level (e.g. -O2, -Os)")
if(USER_OPT_LEVEL)
    add_compile_options(${USER_OPT_LEVEL})
    message(STATUS "User optimization: ${USER_OPT_LEVEL}")
endif()

# === Cross-Platform Warning Flags ===
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang|AppleClang")
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
elseif(CMAKE_C_COMPILER_ID STREQUAL "MSVC")
    add_compile_options(/W4 /WX)
endif()

# === Main Executable ===
add_executable({{PROJECT_NAME}} {{MAIN_FILE}})

# === AddressSanitizer (Debug only, auto-detect, GCC/Clang only) ===
include(Check{{LANG}}SourceCompiles)
option(ENABLE_ASAN "Enable AddressSanitizer" ON)
if(ENABLE_ASAN AND (CMAKE_BUILD_TYPE STREQUAL "Debug") AND (CMAKE_C_COMPILER_ID MATCHES "GNU|Clang|AppleClang"))
    set(CMAKE_REQUIRED_FLAGS "-fsanitize=address")
    check_{{LANG_LOWER}}_source_compiles("
        int main() { return 0; }
    " ASAN_AVAILABLE)
    if(ASAN_AVAILABLE)
        target_compile_options({{PROJECT_NAME}} PRIVATE -fsanitize=address -g -O0)
        target_link_options({{PROJECT_NAME}} PRIVATE -fsanitize=address)
        message(STATUS "AddressSanitizer: ENABLED")
    else()
        message(STATUS "AddressSanitizer: DISABLED (not available on this toolchain)")
    endif()
    unset(CMAKE_REQUIRED_FLAGS)
elseif(ENABLE_ASAN AND NOT (CMAKE_BUILD_TYPE STREQUAL "Debug"))
    message(STATUS "AddressSanitizer: DISABLED (Release build)")
else()
    message(STATUS "AddressSanitizer: DISABLED (not supported on this compiler)")
endif()
)CM";

} // namespace cplan::templates
