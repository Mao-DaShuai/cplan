#pragma once
#include <iostream>
#include <string>
#include <vector>
#include <filesystem>
#include <fstream>
#include <unordered_set>
#include "utils/dep_scanner.hpp"
#include "utils/lib_detector.hpp"
#include "utils/cmake_updater.hpp"

namespace fs = std::filesystem;

namespace cplan::commands {

int parse(const std::string& package_path) {
    // 1. Check we are in a project root
    if (!fs::exists("CMakeLists.txt")) {
        std::cerr << "Error: Not a cplan project root. Run 'cplan new' first.\n";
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

    // 2. Find src/main.c or src/main.cpp
    std::string main_file;
    for (const auto& candidate : {"src/main.cpp", "src/main.c", "src/main.cc", "src/main.cxx"}) {
        if (fs::exists(candidate)) {
            main_file = candidate;
            break;
        }
    }
    if (main_file.empty()) {
        std::cerr << "Error: No main source file found in src/\n";
        std::cerr << "Expected: src/main.cpp or src/main.c\n";
        return 1;
    }

    std::string project_root = fs::current_path().string();

    // 3. Scan dependencies
    std::cout << "Scanning dependencies...\n";
    cplan::utils::ScanResult scan = cplan::utils::scan_dependencies(main_file, project_root);

    // 4. Report scanned source tree
    for (const auto& src : scan.sources) {
        std::cout << "  " << src << "\n";
    }

    // 5. Detect libraries
    std::cout << "\nLibraries detected:\n";
    cplan::utils::LibResult libs = cplan::utils::detect_libraries(scan.all_includes);

    if (!libs.targets.empty()) {
        for (const auto& lt : libs.targets) {
            std::cout << "  <...> -> " << lt.cmake_name;
            if (lt.needs_find_package) {
                std::cout << " (requires find_package(" << lt.find_package_name << "))";
            }
            std::cout << "\n";
        }
    } else {
        std::cout << "  (none detected)\n";
    }

    if (!libs.not_found.empty()) {
        std::cout << "\nUnresolved library headers:\n";
        for (const auto& h : libs.not_found) {
            std::cout << "  <" << h << ">\n";
        }
    }

    // 6. Report missing files
    if (!scan.missing.empty()) {
        std::cout << "\nMissing files:\n";
        for (const auto& m : scan.missing) {
            std::cout << "  " << m << " (file not found)\n";
        }
    }

    // 7. Update CMakeLists.txt
    std::cout << "\nUpdating CMakeLists.txt...\n";
    cplan::utils::CMakeUpdateResult update = cplan::utils::update_cmake(
        "CMakeLists.txt", scan.sources, scan.include_dirs, libs.targets);

    if (update.updated) {
        std::cout << "Updated CMakeLists.txt:\n";
        std::cout << "  + " << update.sources_added << " source files\n";
        if (update.include_dirs_added > 0) {
            std::cout << "  + " << update.include_dirs_added << " include directories\n";
        }
        if (update.find_packages_added > 0) {
            std::cout << "  + " << update.find_packages_added << " find_package calls\n";
        }
        if (update.libs_added > 0) {
            std::cout << "  + " << update.libs_added << " libraries linked\n";
        }
        std::cout << "  Original backed up to " << update.backup_path << "\n";
    } else {
        std::cout << "No changes needed.\n";
    }


    std::string configure_cmd = "cmake -B build";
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
        std::cerr << "CMake configuration (path) failed\n";
        std::cerr << "Check your path: " << package_path << std::endl;
        return ret;
    }

    std::cout << "\nDone.\n";
    return 0;
}

} // namespace cplan::commands
