#pragma once
#include <string>
#include <vector>
#include <unordered_set>
#include <fstream>
#include <regex>
#include <sstream>
#include <filesystem>
#include <iostream>
#include <algorithm>
#include "lib_detector.hpp"  // for LibTarget

namespace fs = std::filesystem;

namespace cplan::utils {

struct CMakeUpdateResult {
    bool updated = false;
    int sources_added = 0;
    int include_dirs_added = 0;
    int libs_added = 0;
    int find_packages_added = 0;
    std::string backup_path;
};

// Parse the project name from CMakeLists.txt
static std::string parse_project_name(const std::string& cmake_content) {
    std::regex proj_re(R"(project\s*\(\s*([^\s\)]+))");
    std::smatch m;
    if (std::regex_search(cmake_content, m, proj_re)) {
        return m[1].str();
    }
    return "";
}

// Check if CMakeLists.txt already has a specific find_package call
static bool has_find_package(const std::string& content, const std::string& pkg_name) {
    std::regex re(R"(find_package\s*\(\s*)" + pkg_name + R"(\s)");
    return std::regex_search(content, re);
}

// Check if CMakeLists.txt already has a target_link_libraries call
static bool has_target_link_libraries(const std::string& content) {
    std::regex re(R"(target_link_libraries\s*\()");
    return std::regex_search(content, re);
}

// Build a nicely formatted source list for add_executable
static std::string build_source_list(const std::string& project_name,
                                      const std::vector<std::string>& sources) {
    std::ostringstream oss;
    oss << "add_executable(" << project_name << "\n";
    for (const auto& s : sources) {
        oss << "    " << s << "\n";
    }
    oss << ")";
    return oss.str();
}

// Build find_package calls
static std::string build_find_packages(const std::vector<std::string>& packages) {
    std::ostringstream oss;
    for (const auto& pkg : packages) {
        oss << "find_package(" << pkg << " REQUIRED)\n";
    }
    return oss.str();
}

// Build target_link_libraries call
static std::string build_target_link_libraries(const std::string& project_name,
                                                const std::vector<std::string>& libs) {
    std::ostringstream oss;
    oss << "target_link_libraries(" << project_name << " PRIVATE\n";
    for (const auto& lib : libs) {
        oss << "    " << lib << "\n";
    }
    oss << ")";
    return oss.str();
}

// Check if CMakeLists.txt already has target_include_directories
static bool has_target_include_directories(const std::string& content) {
    std::regex re(R"(target_include_directories\s*\()");
    return std::regex_search(content, re);
}

// Build target_include_directories call
static std::string build_include_dirs(const std::string& project_name,
                                       const std::unordered_set<std::string>& dirs) {
    std::ostringstream oss;
    oss << "target_include_directories(" << project_name << " PRIVATE\n";
    for (const auto& d : dirs) {
        oss << "    " << d << "\n";
    }
    oss << ")";
    return oss.str();
}

// Main entry: update CMakeLists.txt with new sources, include dirs, and libraries
CMakeUpdateResult update_cmake(
    const std::string& cmake_path,
    const std::vector<std::string>& sources,
    const std::unordered_set<std::string>& include_dirs,
    const std::vector<LibTarget>& lib_targets)
{
    CMakeUpdateResult result;

    // 1. Read original content
    std::ifstream in(cmake_path);
    if (!in.is_open()) {
        std::cerr << "Error: Cannot read " << cmake_path << "\n";
        return result;
    }
    std::string original_content((std::istreambuf_iterator<char>(in)),
                                  std::istreambuf_iterator<char>());
    in.close();

    std::string content = original_content;  // working copy

    // 3. Parse project name
    std::string project_name = parse_project_name(content);
    if (project_name.empty()) {
        std::cerr << "Error: Cannot parse project name from CMakeLists.txt\n";
        return result;
    }

    // 4. Replace add_executable block
    // Match: add_executable(NAME ...) possibly spanning multiple lines until the closing )
    std::regex add_exec_re(R"(add_executable\s*\(\s*[^\s\)]+\s*[^)]*\))");
    std::string new_add_exec = build_source_list(project_name, sources);
    if (std::regex_search(content, add_exec_re)) {
        content = std::regex_replace(content, add_exec_re, new_add_exec);
        result.sources_added = static_cast<int>(sources.size());
    }

    // 5. Insert/update target_include_directories
    if (!include_dirs.empty()) {
        std::string new_tid = build_include_dirs(project_name, include_dirs);
        if (has_target_include_directories(content)) {
            std::regex tid_re(R"(target_include_directories\s*\([^)]+\))");
            content = std::regex_replace(content, tid_re, new_tid);
        } else {
            // Insert after add_executable's closing )
            size_t pos = content.find("add_executable");
            if (pos != std::string::npos) {
                size_t close = pos;
                int depth = 0;
                bool started = false;
                for (size_t i = pos; i < content.size(); i++) {
                    if (content[i] == '(') { depth++; started = true; }
                    if (content[i] == ')') { depth--;
                        if (started && depth == 0) { close = i + 1; break; }
                    }
                }
                content.insert(close, "\n\n" + new_tid);
            }
        }
        result.include_dirs_added = static_cast<int>(include_dirs.size());
    }

    // 6. Insert find_package calls (before add_executable, if not already present)
    std::vector<std::string> new_find_packages;
    for (const auto& lt : lib_targets) {
        if (lt.needs_find_package && !lt.find_package_name.empty() &&
            !has_find_package(content, lt.find_package_name)) {
            new_find_packages.push_back(lt.find_package_name);
        }
    }
    if (!new_find_packages.empty()) {
        std::string fps = build_find_packages(new_find_packages);
        // Insert before add_executable
        size_t pos = content.find("add_executable");
        if (pos != std::string::npos) {
            content.insert(pos, fps + "\n");
            result.find_packages_added = static_cast<int>(new_find_packages.size());
        }
    }

    // 6. Collect library names for target_link_libraries
    std::vector<std::string> lib_names;
    for (const auto& lt : lib_targets) {
        lib_names.push_back(lt.cmake_name);
    }

    if (!lib_names.empty()) {
        std::string new_tll = build_target_link_libraries(project_name, lib_names);
        if (has_target_link_libraries(content)) {
            // Replace existing target_link_libraries
            std::regex tll_re(R"(target_link_libraries\s*\([^)]+\))");
            content = std::regex_replace(content, tll_re, new_tll);
        } else {
            // Append after add_executable's closing )
            size_t pos = content.find("add_executable");
            if (pos != std::string::npos) {
                // Find the matching closing paren
                size_t close = pos;
                int depth = 0;
                bool started = false;
                for (size_t i = pos; i < content.size(); i++) {
                    if (content[i] == '(') { depth++; started = true; }
                    if (content[i] == ')') { depth--;
                        if (started && depth == 0) { close = i + 1; break; }
                    }
                }
                content.insert(close, "\n\n" + new_tll);
            }
        }
        result.libs_added = static_cast<int>(lib_names.size());
    }

    // 7. Compare — if nothing changed, skip backup and write
    if (content == original_content) {
        result.updated = false;
        return result;
    }

    // 8. Backup original
    std::string backup_path = cmake_path + ".bak";
    {
        std::ofstream bak(backup_path);
        if (!bak.is_open()) {
            std::cerr << "Error: Cannot write backup " << backup_path << "\n";
            return result;
        }
        bak << original_content;
    }
    result.backup_path = backup_path;

    // 9. Write updated content
    {
        std::ofstream out(cmake_path);
        if (!out.is_open()) {
            std::cerr << "Error: Cannot write " << cmake_path << "\n";
            return result;
        }
        out << content;
    }

    result.updated = true;
    return result;
}

} // namespace cplan::utils
