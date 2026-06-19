#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <cstdlib>
#include <iostream>

namespace cplan::utils {

struct LibTarget {
    std::string cmake_name;         // e.g. "Threads::Threads", "CURL::CURL"
    bool needs_find_package;        // true = requires find_package(X REQUIRED)
    std::string find_package_name;  // e.g. "CURL", "OpenSSL"
};

struct LibResult {
    std::vector<LibTarget> targets;
    std::vector<std::string> not_found;  // headers that couldn't be resolved
};

// Level 1: Built-in mapping from header pattern to CMake target.
// Patterns support prefix matching (e.g. "boost/" matches "boost/any.hpp").
static const std::vector<std::pair<std::string, LibTarget>> BUILTIN_MAP = {
    // POSIX / System
    {"pthread.h",       {"Threads::Threads",    true,  "Threads"}},
    {"math.h",          {"m",                   false, ""}},
    {"cmath",           {"m",                   false, ""}},
    {"dlfcn.h",         {"${CMAKE_DL_LIBS}",    false, ""}},
    {"rt.h",            {"rt",                  false, ""}},

    // Common C libraries
    {"zlib.h",          {"ZLIB::ZLIB",          true,  "ZLIB"}},
    {"curl/curl.h",     {"CURL::CURL",          true,  "CURL"}},
    {"openssl/ssl.h",   {"OpenSSL::SSL",        true,  "OpenSSL"}},
    {"openssl/crypto.h",{"OpenSSL::Crypto",     true,  "OpenSSL"}},
    {"sqlite3.h",       {"SQLite::SQLite",      true,  "SQLite"}},
    {"readline/readline.h", {"Readline::Readline", true, "Readline"}},
    {"ncurses.h",       {"Curses::Curses",      true,  "Curses"}},

    // C++ libraries
    {"fmt/core.h",      {"fmt::fmt",            true,  "fmt"}},
    {"nlohmann/json.hpp", {"nlohmann_json::nlohmann_json", true, "nlohmann_json"}},
    {"spdlog/spdlog.h", {"spdlog::spdlog",      true,  "spdlog"}},
    {"cxxopts.hpp",     {"cxxopts::cxxopts",    true,  "cxxopts"}},
    {"yaml-cpp/yaml.h", {"yaml-cpp::yaml-cpp",  true,  "yaml-cpp"}},
    {"gtest/gtest.h",   {"GTest::GTest",        true,  "GTest"}},
    {"catch2/catch_test_macros.hpp", {"Catch2::Catch2", true, "Catch2"}},

    // Graphics / Windowing
    {"SDL2/SDL.h",      {"SDL2::SDL2",          true,  "SDL2"}},
    {"SDL.h",           {"SDL::SDL",            true,  "SDL"}},
    {"glfw3.h",         {"glfw",                true,  "glfw3"}},
    {"GL/gl.h",         {"OpenGL::GL",          true,  "OpenGL"}},
    {"GL/glew.h",       {"GLEW::GLEW",          true,  "GLEW"}},
    {"glad/gl.h",       {"glad::glad",          true,  "glad"}},
    {"vulkan/vulkan.h", {"Vulkan::Vulkan",      true,  "Vulkan"}},
    {"imgui.h",         {"imgui::imgui",        true,  "imgui"}},
    {"SFML/Graphics.hpp", {"SFML::Graphics",    true,  "SFML"}},

    // Boost (prefix match via "boost/")
    {"boost/",          {"Boost::boost",        true,  "Boost"}},

    // Networking
    {"websocketpp/config/asio_no_tls.hpp", {"websocketpp::websocketpp", true, "websocketpp"}},
    {"grpcpp/grpcpp.h", {"gRPC::grpc++",       true,  "gRPC"}},
    {"protobuf/any.pb.h", {"protobuf::libprotobuf", true, "Protobuf"}},
};

// Level 2: pkg-config probe
static std::string probe_pkg_config(const std::string& package_name) {
    std::string cmd = "pkg-config --exists " + package_name + " >nul 2>&1";
    int ret = std::system(cmd.c_str());
    if (ret == 0) {
        return package_name;
    }
    return "";
}

// Level 3: CMake find_package probe (lightweight)
static std::string probe_cmake_find_package(const std::string& package_name) {
    std::string cmd = "cmake --find-package -DNAME=" + package_name +
                      " -DCOMPILER_ID=GNU -DLANGUAGE=CXX -DMODE=EXIST >nul 2>&1";
    int ret = std::system(cmd.c_str());
    if (ret == 0) {
        return package_name;
    }
    return "";
}

// Guess a pkg-config / cmake package name from a header path.
// e.g. "curl/curl.h" -> tries "libcurl", "curl", "curl-dev"
static std::string guess_package_name(const std::string& header) {
    std::string h = header;

    // Extract the top-level directory or filename stem
    size_t slash = h.find('/');
    std::string stem = (slash != std::string::npos) ? h.substr(0, slash) : h;

    // Remove .h / .hpp extension
    size_t dot = stem.rfind('.');
    if (dot != std::string::npos) {
        stem = stem.substr(0, dot);
    }

    // Candidates to try with pkg-config
    std::vector<std::string> candidates = {
        "lib" + stem,
        stem,
        stem + "-dev",
    };

    for (const auto& c : candidates) {
        std::string result = probe_pkg_config(c);
        if (!result.empty()) return result;
    }

    return "";
}

// Known standard C/C++ headers — silently skipped (not unresolved)
static bool is_standard_header(const std::string& header) {
    static const std::unordered_set<std::string> std_headers = {
        // C++ Standard Library
        "iostream", "string", "vector", "map", "set", "unordered_map", "unordered_set",
        "algorithm", "memory", "functional", "utility", "iterator", "numeric",
        "fstream", "sstream", "iomanip", "ios", "streambuf",
        "thread", "mutex", "condition_variable", "future", "atomic", "chrono",
        "regex", "random", "filesystem", "type_traits", "tuple", "array",
        "deque", "list", "forward_list", "stack", "queue", "bitset",
        "exception", "stdexcept", "new", "typeinfo", "limits", "compare",
        "span", "optional", "variant", "any", "string_view",
        "cstddef", "cstdint", "cstdio", "cstdlib", "cstring", "cmath",
        "cassert", "cerrno", "climits", "cfloat", "ctime", "csignal",
        // C Standard Library
        "stdio.h", "stdlib.h", "string.h", "math.h", "errno.h",
        "stdint.h", "stddef.h", "limits.h", "float.h", "time.h",
        "signal.h", "assert.h", "ctype.h", "stdarg.h", "setjmp.h",
        "locale.h", "stdbool.h", "inttypes.h",
    };
    // Strip .h / .hpp to check
    std::string h = header;
    return std_headers.count(h) > 0;
}

// Main entry: detect libraries from a set of system includes
LibResult detect_libraries(const std::unordered_set<std::string>& system_includes) {
    LibResult result;
    std::unordered_set<std::string> seen_targets;  // dedup

    for (const auto& header : system_includes) {
        // Skip standard C/C++ headers
        if (is_standard_header(header)) continue;

        bool found = false;

        // Level 1: Check built-in mapping table (prefix match)
        for (const auto& [pattern, target] : BUILTIN_MAP) {
            if (header == pattern ||
                (pattern.back() == '/' && header.compare(0, pattern.size(), pattern) == 0)) {
                if (!seen_targets.count(target.cmake_name)) {
                    seen_targets.insert(target.cmake_name);
                    result.targets.push_back(target);
                }
                found = true;
                break;
            }
        }
        if (found) continue;

        // Level 2: pkg-config probe
        std::string pkg = guess_package_name(header);
        if (!pkg.empty()) {
            LibTarget lt;
            lt.cmake_name = pkg;
            lt.needs_find_package = false;
            if (!seen_targets.count(lt.cmake_name)) {
                seen_targets.insert(lt.cmake_name);
                result.targets.push_back(lt);
            }
            found = true;
            continue;
        }

        // Level 3: cmake --find-package probe
        std::string cmake_pkg = guess_package_name(header);
        std::string probe_result = probe_cmake_find_package(
            cmake_pkg.empty() ? header : cmake_pkg);
        if (!probe_result.empty()) {
            LibTarget lt;
            lt.cmake_name = probe_result + "::" + probe_result;
            lt.needs_find_package = true;
            lt.find_package_name = probe_result;
            if (!seen_targets.count(lt.cmake_name)) {
                seen_targets.insert(lt.cmake_name);
                result.targets.push_back(lt);
            }
            found = true;
            continue;
        }

        if (!found) {
            result.not_found.push_back(header);
        }
    }

    return result;
}

} // namespace cplan::utils
