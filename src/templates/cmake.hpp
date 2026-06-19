#pragma once
#include <string_view>

namespace cplan::templates {

constexpr std::string_view CMAKELISTS_TEMPLATE = R"CM(cmake_minimum_required(VERSION 3.15)
project({{PROJECT_NAME}} VERSION 0.1.0 LANGUAGES {{LANG}})

# === C/C++ Standard ===
set(CMAKE_{{LANG}}_STANDARD {{STANDARD}})
set(CMAKE_{{LANG}}_STANDARD_REQUIRED ON)
set(CMAKE_{{LANG}}_EXTENSIONS OFF)

# === Cross-Platform Warning Flags ===
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang|AppleClang")
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
elseif(CMAKE_C_COMPILER_ID STREQUAL "MSVC")
    add_compile_options(/W4 /WX)
endif()

# === Main Executable ===
add_executable({{PROJECT_NAME}} {{MAIN_FILE}})

# === AddressSanitizer (GCC/Clang only, optional) ===
option(ENABLE_ASAN "Enable AddressSanitizer" ON)
if(ENABLE_ASAN AND (CMAKE_C_COMPILER_ID MATCHES "GNU|Clang|AppleClang"))
    target_compile_options({{PROJECT_NAME}} PRIVATE -fsanitize=address -g -O0)
    target_link_options({{PROJECT_NAME}} PRIVATE -fsanitize=address)
    message(STATUS "AddressSanitizer: ENABLED")
else()
    message(STATUS "AddressSanitizer: DISABLED (not supported on this compiler)")
endif()
)CM";

} // namespace cplan::templates
