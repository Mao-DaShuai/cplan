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
};

// Resolve a local include path relative to the including file's directory.
// Tries multiple resolution strategies:
//   1. relative to including file's directory
//   2. relative to project root
//   3. relative to project_root/src (for includes that omit "src/")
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

    return "";
}

// Find the matching .cpp or .c file for a given header.
// e.g. "src/utils/math.hpp" -> checks "src/utils/math.cpp", "src/utils/math.c", etc.
static std::string find_matching_source(const std::string& header_path) {
    fs::path hp = header_path;
    fs::path stem = hp.stem();
    fs::path parent = hp.parent_path();

    for (const auto& ext : {".cpp", ".c", ".cc", ".cxx"}) {
        fs::path candidate = parent / (stem.string() + std::string(ext));
        if (fs::exists(candidate)) {
            return candidate.string();
        }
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

    std::string line;
    while (std::getline(in, line)) {
        std::smatch m;
        if (std::regex_search(line, m, local_re)) {
            local_includes.push_back(m[1].str());
        }
        if (std::regex_search(line, m, system_re)) {
            system_includes.push_back(m[1].str());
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

        if (visited.count(norm)) continue;
        visited.insert(norm);

        // Only .c/.cpp/.cc/.cxx files are compilation units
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
            if (!visited.count(resolved)) {
                queue.push(resolved);
            }

            // Also try to find matching .cpp/.c for this header
            std::string matching_src = find_matching_source(resolved);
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
