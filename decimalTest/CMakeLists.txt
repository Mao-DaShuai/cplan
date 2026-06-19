cmake_minimum_required(VERSION 3.15)
project(decimalTest VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang|AppleClang")
    add_compile_options(-Wall -Wextra -Wpedantic)
elseif(CMAKE_C_COMPILER_ID STREQUAL "MSVC")
    add_compile_options(/W4 /WX)
endif()

add_executable(decimalTest
    src/main.c
    src/decimal.c
)

target_include_directories(decimalTest PRIVATE
    include/
)

include(CheckCSourceCompiles)
option(ENABLE_ASAN "Enable AddressSanitizer" ON)
if(ENABLE_ASAN AND (CMAKE_C_COMPILER_ID MATCHES "GNU|Clang|AppleClang"))
    set(CMAKE_REQUIRED_FLAGS "-fsanitize=address")
    check_c_source_compiles("
        int main() { return 0; }
    " ASAN_AVAILABLE)
    if(ASAN_AVAILABLE)
        target_compile_options(decimalTest PRIVATE -fsanitize=address -g -O0)
        target_link_options(decimalTest PRIVATE -fsanitize=address)
        message(STATUS "AddressSanitizer: ENABLED")
    else()
        message(STATUS "AddressSanitizer: DISABLED (not available on this toolchain)")
    endif()
    unset(CMAKE_REQUIRED_FLAGS)
else()
    message(STATUS "AddressSanitizer: DISABLED (not supported on this compiler)")
endif()
