#pragma once
#include <iostream>
#include <cstdlib>
#include <filesystem>
#include <string>
#include <algorithm>
#include "command.hpp"
#include "utils/generator.hpp"

namespace fs = std::filesystem;

namespace cplan::commands {

int build(const std::string& generator, const std::string& package_path, const BuildConfig& config) {
    // 1. Check we are in a project root
    if (!fs::exists("CMakeLists.txt")) {
        std::cerr << "Error: No CMakeLists.txt found. Are you in a cplan project root?\n";
        std::cerr << "Run 'cplan new <name> --lang c|cpp' first.\n";
        return 1;
    }

    // 2. Check cmake is available
    if (std::system("cmake --version >nul 2>&1") != 0) {
        std::cerr << "Error: CMake not found on PATH.\n";
        std::cerr << "Install CMake 3.15+ from https://cmake.org\n";
        return 1;
    }

    if (!package_path.empty()) {
        // 检查 --path 是否满足要求
        if ((package_path.at(0) != '\"') or (*package_path.rbegin() != '\"')) {
            std::cerr << "Error: Package path need to begin '\"' and end '\"'";
            std::cerr << "Like: \"D:\\YouLibPath\"";
            return 1;
        }
    }

    // 3. Resolve generator (explicit or auto-detected)
    std::string gen = cplan::utils::resolve_generator(generator);

    // 4. Build type
    std::string build_type = config.release ? "Release" : "Debug";

    std::cout << "Building project (" << build_type;
    if (!config.opt_level.empty()) {
        std::cout << ", -O" << config.opt_level;
    }
    std::cout << ")...\n";

    // 5. CMake configure
    std::cout << "  -> Running CMake configure...\n";
    std::string configure_cmd = "cmake -B build";
    configure_cmd += " -DCMAKE_BUILD_TYPE=" + build_type;

    // Optimization override
    if (!config.opt_level.empty()) {
        std::string opt_flag = "-O" + config.opt_level;
        configure_cmd += " -DUSER_OPT_LEVEL=" + opt_flag;
    }

    if (!gen.empty()) {
        configure_cmd += " -G \"" + gen + "\"";
        std::cout << "    Generator: " << gen << "\n";
    }

    if (!package_path.empty()) {
        configure_cmd += " -DCMAKE_PREFIX_PATH=" + package_path;
        std::cout << "    Set Find Package Path :" << std::endl;
        auto package_it = package_path.begin() + 1;
        while (package_it != package_path.end())
        {
            std::cout << "        ";
            while (*package_it != ';' and *package_it != '\"')
            {
                std::cout << *package_it;
                package_it++;
            }
            package_it++;
            std::cout << std::endl;
        }
    }

    int ret = std::system(configure_cmd.c_str());
    if (ret != 0) {
        std::cerr << "CMake configuration failed\n";
        return ret;
    }

    // 6. CMake build
    std::cout << "  -> Compiling...\n";
    std::string build_cmd = "cmake --build build --parallel --config " + build_type;
    ret = std::system(build_cmd.c_str());
    if (ret != 0) {
        std::cerr << "Build failed\n";
        return ret;
    }

    std::cout << "Build complete!\n";
    std::cout << "Run: cplan run\n";
    return 0;
}

} // namespace cplan::commands
