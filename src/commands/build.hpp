#pragma once
#include <iostream>
#include <cstdlib>
#include <filesystem>
#include "utils/generator.hpp"

namespace fs = std::filesystem;

namespace cplan::commands {

int build(const std::string& generator) {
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

    // 3. Resolve generator (explicit or auto-detected)
    std::string gen = cplan::utils::resolve_generator(generator);

    std::cout << "Building project...\n";

    // 4. CMake configure
    std::cout << "  -> Running CMake configure...\n";
    std::string configure_cmd = "cmake -B build";
    if (!gen.empty()) {
        configure_cmd += " -G \"" + gen + "\"";
        std::cout << "     Generator: " << gen << "\n";
    }
    int ret = std::system(configure_cmd.c_str());
    if (ret != 0) {
        std::cerr << "CMake configuration failed\n";
        return ret;
    }

    // 5. CMake build
    std::cout << "  -> Compiling...\n";
    ret = std::system("cmake --build build --parallel --config Debug");
    if (ret != 0) {
        std::cerr << "Build failed\n";
        return ret;
    }

    std::cout << "Build complete!\n";
    std::cout << "Run: cplan run\n";
    return 0;
}

} // namespace cplan::commands
