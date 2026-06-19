#pragma once
#include <iostream>
#include <string>
#include <filesystem>
#include <fstream>
#include <regex>
#include "templates/cmake.hpp"
#include "templates/main_c.hpp"
#include "templates/main_cpp.hpp"
#include "commands/parse.hpp"

namespace fs = std::filesystem;

namespace cplan::commands {

// Replace ALL placeholders in a string (same as new.hpp)
static std::string replace_all_upd(const std::string& input,
                                    const std::string& project_name,
                                    const std::string& lang,
                                    const std::string& standard,
                                    const std::string& main_file,
                                    const std::string& lang_lower) {
    std::string result = input;
    result = std::regex_replace(result, std::regex("\\{\\{PROJECT_NAME\\}\\}"), project_name);
    result = std::regex_replace(result, std::regex("\\{\\{LANG_LOWER\\}\\}"), lang_lower);
    result = std::regex_replace(result, std::regex("\\{\\{LANG\\}\\}"), lang);
    result = std::regex_replace(result, std::regex("\\{\\{STANDARD\\}\\}"), standard);
    result = std::regex_replace(result, std::regex("\\{\\{MAIN_FILE\\}\\}"), main_file);
    return result;
}

int update(const std::string& lang) {
    // 1. Validate language
    if (lang != "c" && lang != "cpp") {
        std::cerr << "Error: Language must be 'c' or 'cpp'\n";
        std::cerr << "Usage: cplan update --lang c|cpp\n";
        return 1;
    }

    // 2. Check we are in a project root
    if (!fs::exists("CMakeLists.txt")) {
        std::cerr << "Error: Not a cplan project root. Run 'cplan new' first.\n";
        return 1;
    }

    // 3. Parse existing project name from current CMakeLists.txt
    std::string project_name;
    {
        std::ifstream in("CMakeLists.txt");
        if (in.is_open()) {
            std::string content((std::istreambuf_iterator<char>(in)),
                                 std::istreambuf_iterator<char>());
            std::regex proj_re(R"(project\s*\(\s*([^\s\)]+))");
            std::smatch m;
            if (std::regex_search(content, m, proj_re)) {
                project_name = m[1].str();
            }
        }
    }
    if (project_name.empty()) {
        // Fallback: use current directory name
        project_name = fs::current_path().filename().string();
    }

    // 4. Compute template variables
    std::string lang_cmake  = (lang == "c") ? "C" : "CXX";
    std::string lang_lower  = (lang == "c") ? "c" : "cxx";
    std::string standard    = (lang == "c") ? "11" : "17";
    std::string main_file   = (lang == "c") ? "src/main.c" : "src/main.cpp";
    std::string lang_label  = (lang == "c") ? "C" : "C++";

    std::cout << "Updating " << lang_label << " project: " << project_name << "\n";

    // 5. Regenerate CMakeLists.txt from latest template
    std::cout << "  -> Regenerating CMakeLists.txt...\n";
    std::string cmake_content = replace_all_upd(
        std::string(cplan::templates::CMAKELISTS_TEMPLATE),
        project_name, lang_cmake, standard, main_file, lang_lower);
    {
        std::ofstream out("CMakeLists.txt");
        if (!out.is_open()) {
            std::cerr << "Error: Cannot write CMakeLists.txt\n";
            return 1;
        }
        out << cmake_content;
    }

    std::cout << "Done. Running auto-dependency scan...\n\n";

    // 7. Auto-run cplan parse to rescan dependencies
    return cplan::commands::parse();
}

} // namespace cplan::commands
