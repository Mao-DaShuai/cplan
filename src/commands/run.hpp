#pragma once
#include <iostream>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <regex>
#include <string>
#include "utils/generator.hpp"

namespace fs = std::filesystem;

namespace cplan::commands {

int run(const std::string& generator) {
    // 1. Check we are in a project root
    if (!fs::exists("CMakeLists.txt")) {
        std::cerr << "Error: No CMakeLists.txt found. Are you in a cplan project root?\n";
        return 1;
    }

    // 2. Resolve generator (explicit or auto-detected)
    std::string gen = cplan::utils::resolve_generator(generator);

    // 3. Build first
    std::cout << "Building before run...\n";
    std::string configure_cmd = "cmake -B build";
    if (!gen.empty()) {
        configure_cmd += " -G \"" + gen + "\"";
        std::cout << "  Generator: " << gen << "\n";
    }
    std::cout << std::flush;
    std::string build_cmd = configure_cmd + " && cmake --build build --parallel --config Debug";
    int ret = std::system(build_cmd.c_str());
    if (ret != 0) {
        std::cerr << "Build failed\n";
        return ret;
    }

    // 4. Parse project name from CMakeLists.txt
    std::string exe_name;
    {
        std::ifstream cmake_file("CMakeLists.txt");
        if (cmake_file.is_open()) {
            std::string line;
            std::regex project_regex(R"(project\s*\(\s*([^\s\)]+))");
            std::smatch match;
            while (std::getline(cmake_file, line)) {
                if (std::regex_search(line, match, project_regex)) {
                    exe_name = match[1].str();
                    break;
                }
            }
        }
    }

    // 5. Find binary (search build/ recursively for multi-config generators)
    std::string exe_path;

    auto check_dir = [&](const std::string& dir) -> bool {
        if (!fs::exists(dir)) return false;
        for (const auto& entry : fs::directory_iterator(dir)) {
            if (!fs::is_directory(entry)) {
                std::string path = entry.path().string();
#ifdef _WIN32
                if (path.size() >= 4 && path.compare(path.size() - 4, 4, ".exe") == 0) {
#else
                if (path.find('.') == std::string::npos ||
                    entry.path().extension() == "") {
#endif
                    exe_path = path;
                    return true;
                }
            }
        }
        return false;
    };

    // Try: build/<name>.exe, build/Debug/<name>.exe, build/Release/<name>.exe
    if (!exe_name.empty()) {
        for (const auto& subdir : {"build", "build/Debug", "build/Release"}) {
#ifdef _WIN32
            std::string candidate = std::string(subdir) + "/" + exe_name + ".exe";
#else
            std::string candidate = std::string(subdir) + "/" + exe_name;
#endif
            if (fs::exists(candidate)) {
                exe_path = candidate;
                break;
            }
        }
    }

    // Fallback: scan build/ subdirectories for any executable
    if (exe_path.empty()) {
        for (const auto& subdir : {"build", "build/Debug", "build/Release"}) {
            if (check_dir(subdir)) break;
        }
    }

    if (exe_path.empty()) {
        std::cerr << "Error: Cannot find executable in build/\n";
        std::cerr << "Searched for: " << exe_name << "\n";
        return 1;
    }

    // 6. Execute
    std::cout << "Running: " << exe_path << std::endl;
#ifdef _WIN32
    // Convert / to \ for cmd.exe compatibility
    std::string cmd = exe_path;
    for (auto& c : cmd) { if (c == '/') c = '\\'; }
#else
    std::string cmd = "./" + exe_path;
#endif
    std::cout << std::flush;  // flush before system() to fix output ordering
    return std::system(cmd.c_str());
}

} // namespace cplan::commands
