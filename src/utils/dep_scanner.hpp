#pragma once
#include <string>
#include <vector>
#include <unordered_set>
#include <queue>
#include <fstream>
#include <regex>
#include <filesystem>
#include <iostream>

namespace fs = std::filesystem;

namespace cplan::utils {

struct ScanResult {
    std::vector<std::string> sources;        // all .c/.cpp compilation units found
    std::vector<std::string> missing;        // #include "..." paths with no matching file
    std::unordered_set<std::string> all_includes; // all #include <...> from all files
    std::unordered_set<std::string> include_dirs; // include dirs for target_include_directories
};

// Recursively search the project directory for a file matching include_str.
// Checks exact relative path first, then tries filename-only match.
// Skips build/ and hidden directories.
static std::string search_project_for_file(
    const std::string& project_root,
    const std::string& include_str)
{
    // Extract just the filename (last component after the last /)
    fs::path inc_path(include_str);
    std::string filename = inc_path.filename().string();

    try {
        for (const auto& entry : fs::recursive_directory_iterator(project_root,
                fs::directory_options::skip_permission_denied)) {
            // Skip build directory
            std::string ep = entry.path().string();
            for (auto& c : ep) { if (c == '\\') c = '/'; }
            if (ep.find("/build/") != std::string::npos ||
                ep.find("/build") == ep.size() - 6 ||  // ends with /build
                ep.find("/.") != std::string::npos) {   // hidden dirs
                // Still need to descend into subdirs but skip files in build/ and .dirs
                // 仍需深入子目录，但跳过build/和.dirs中的文件
                if (entry.is_directory()) {
                    if (ep.find("/build/") != std::string::npos ||
                        ep.find("/build") == ep.size() - 6 ||
                        ep.find("/.") != std::string::npos) {
                        continue;
                    }
                }
            }

            if (entry.is_regular_file()) {
                // Check if this file matches the include path (as suffix or filename match)
                // 检查此文件是否与包含路径匹配（作为后缀或文件名匹配）
                std::string entry_str = entry.path().string();
                for (auto& c : entry_str) { if (c == '\\') c = '/'; }

                // Match: entry path ends with the include_str
                // e.g. include_str = "utils/math.hpp", entry = ".../src/utils/math.hpp"
                if (entry_str.size() >= include_str.size() &&
                    entry_str.compare(entry_str.size() - include_str.size(),
                                      include_str.size(), include_str) == 0) {
                    return entry_str;
                }

                // Match: entry filename equals include filename
                // e.g. include_str = "math.hpp", entry = ".../src/utils/math.hpp"
                if (entry.path().filename().string() == filename) {
                    return entry_str;
                }
            }
        }
    } catch (...) {
        // Skip permission errors, etc.
    }

    return "";
}

// Resolve a local include path relative to the including file's directory.
// Tries multiple resolution strategies:
//   1. relative to including file's directory
//   2. relative to project root
//   3. relative to project_root/src (for includes that omit "src/")
//   4. recursive search in entire project directory
static std::string resolve_include_path(
    const std::string& includer_path,
    const std::string& include_str,
    const std::string& project_root)
{
    fs::path includer_dir = fs::path(includer_path).parent_path();

    // Try 1: relative to the includer's directory
    fs::path candidate1 = includer_dir / include_str;
    if (fs::exists(candidate1)) {
        return candidate1.string();
    }

    // Try 2: relative to project root
    fs::path candidate2 = fs::path(project_root) / include_str;
    if (fs::exists(candidate2)) {
        return candidate2.string();
    }

    // Try 3: relative to project_root/src
    fs::path candidate3 = fs::path(project_root) / "src" / include_str;
    if (fs::exists(candidate3)) {
        return candidate3.string();
    }

    // Try 4: relative to project_root/include
    fs::path candidate4 = fs::path(project_root) / "include" / include_str;
    if (fs::exists(candidate4)) {
        return candidate4.string();
    }

    // Try 5: recursive search in entire project directory
    std::string found = search_project_for_file(project_root, include_str);
    if (!found.empty()) {
        return found;
    }

    return "";
}

// Find the matching .cpp or .c file for a given header.
// First checks same directory, then searches entire project recursively.
// e.g. "include/decimal.h" -> checks "include/decimal.c" then searches for "decimal.c" anywhere
static std::string find_matching_source(const std::string& header_path,
                                         const std::string& project_root) {
    fs::path hp = header_path;
    fs::path stem = hp.stem();
    fs::path parent = hp.parent_path();

    // Try same directory first
    for (const auto& ext : {".cpp", ".c", ".cc", ".cxx"}) {
        fs::path candidate = parent / (stem.string() + std::string(ext));
        if (fs::exists(candidate)) {
            return candidate.string();
        }
    }

    // Search entire project for a matching source file
    std::string target = stem.string() + ".c";
    std::string found_c = search_project_for_file(project_root, target);
    if (!found_c.empty()) return found_c;

    target = stem.string() + ".cpp";
    std::string found_cpp = search_project_for_file(project_root, target);
    if (!found_cpp.empty()) return found_cpp;

    for (const auto& ext : {".cc", ".cxx"}) {
        target = stem.string() + std::string(ext);
        std::string found = search_project_for_file(project_root, target);
        if (!found.empty()) return found;
    }

    return "";
}

// Extract #include "..." and #include <...> directives from a source file.
// Returns pair: { local_includes, system_includes }
static std::pair<std::vector<std::string>, std::vector<std::string>>
extract_includes(const std::string& file_path) {
    std::vector<std::string> local_includes;
    std::vector<std::string> system_includes;

    std::ifstream in(file_path);
    if (!in.is_open()) return {local_includes, system_includes};

    std::regex local_re(R"(#include\s+\"([^\"]+)\")");
    std::regex system_re(R"(#include\s+<([^>]+)>)");

    // 当超过40行没有头文件时直接结束
    int consecutive_non_include = 0;
    const int MAX_EMPTY_LINES = 40;
    std::string line;
    while (std::getline(in, line) && consecutive_non_include < MAX_EMPTY_LINES) {
        std::smatch m;
        if (std::regex_search(line, m, local_re)) {
            local_includes.push_back(m[1].str());
            consecutive_non_include = 0;
        } else if (std::regex_search(line, m, system_re)) {
            system_includes.push_back(m[1].str());
            consecutive_non_include = 0;
        } else {
            consecutive_non_include++;
        }
    }
    return {local_includes, system_includes};
}

// Main entry: BFS scan starting from main_file, collecting all compilation units.
ScanResult scan_dependencies(const std::string& main_file, const std::string& project_root) {
    ScanResult result;
    std::unordered_set<std::string> visited;
    std::queue<std::string> queue;

    queue.push(main_file);

    while (!queue.empty()) {
        std::string current = queue.front();
        queue.pop();

        // Normalize path to absolute + forward slashes
        std::string norm = fs::absolute(current).string();
        for (auto& c : norm) { if (c == '\\') c = '/'; }

        if (visited.count(norm)) continue;    // 查找文件是否放入无序元组
        visited.insert(norm);

        // Only .c/.cpp/.cc/.cxx files are compilation units
        // 只查找C/CPP的源文件
        fs::path cp = norm;
        std::string ext = cp.extension().string();
        if (ext == ".c" || ext == ".cpp" || ext == ".cc" || ext == ".cxx") {
            result.sources.push_back(norm);
        }

        // Parse includes from this file
        auto [locals, systems] = extract_includes(current);
        for (const auto& sys : systems) {
            result.all_includes.insert(sys);
        }

        for (const auto& loc : locals) {
            std::string resolved = resolve_include_path(current, loc, project_root);
            if (resolved.empty()) {
                result.missing.push_back(loc);
                continue;
            }

            // Normalize to absolute path + forward slashes
            resolved = fs::absolute(resolved).string();
            for (auto& c : resolved) { if (c == '\\') c = '/'; }

            // Extract include directory: the prefix of resolved minus include_str
            // e.g. resolved=".../include/decimal.h", loc="decimal.h" → include dir = "include/"
            std::string abs_root = fs::absolute(project_root).string();
            for (auto& c : abs_root) { if (c == '\\') c = '/'; }
            std::string resolved_rel = resolved;
            if (resolved_rel.find(abs_root) == 0) {
                resolved_rel = resolved_rel.substr(abs_root.size());
                if (resolved_rel.front() == '/') resolved_rel.erase(0, 1);
            }
            if (resolved_rel.size() > loc.size() &&
                resolved_rel.compare(resolved_rel.size() - loc.size(), loc.size(), loc) == 0) {
                std::string inc_dir = resolved_rel.substr(0, resolved_rel.size() - loc.size());
                if (!inc_dir.empty()) {
                    result.include_dirs.insert(inc_dir);
                }
            }

            if (!visited.count(resolved)) {
                queue.push(resolved);
            }

            // Also try to find matching .cpp/.c for this header
            std::string matching_src = find_matching_source(resolved, project_root);
            if (!matching_src.empty()) {
                for (auto& c : matching_src) { if (c == '\\') c = '/'; }
                if (!visited.count(matching_src)) {
                    queue.push(matching_src);
                }
            }
        }
    }

    // Convert absolute source paths back to relative (for CMakeLists.txt)
    fs::path root = fs::absolute(project_root);
    for (auto& src : result.sources) {
        std::string rel = fs::relative(fs::path(src), root).string();
        for (auto& c : rel) { if (c == '\\') c = '/'; }
        src = rel;
    }

    return result;
}

} // namespace cplan::utils
