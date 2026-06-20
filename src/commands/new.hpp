#pragma once
#include <iostream>
#include <string>
#include <filesystem>
#include <fstream>
#include <regex>
#include "templates/cmake.hpp"
#include "templates/main_c.hpp"
#include "templates/main_cpp.hpp"

namespace fs = std::filesystem;

namespace cplan::commands {

// Replace ALL placeholders in a string
static std::string replace_all(const std::string& input,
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

int new_project(const std::string& project_name, const std::string& lang) {
    // 1. Validate language
    if (lang != "c" && lang != "cpp") {
        std::cerr << "Error: Language must be 'c' or 'cpp'\n";
        return 1;
    }

    // 2. Validate project name
    if (!std::regex_match(project_name, std::regex("^[a-zA-Z0-9_][a-zA-Z0-9_-]*$"))) {
        std::cerr << "Error: Invalid project name. Use only letters, numbers, underscore, hyphen.\n";
        return 1;
    }

    // 3. Check target directory doesn't already exist
    fs::path project_path = fs::current_path() / project_name;
    if (fs::exists(project_path)) {
        std::cerr << "Error: Directory \"" << project_name << "\" already exists\n";
        return 1;
    }

    // 4. Compute template variables
    std::string lang_cmake  = (lang == "c") ? "C" : "CXX";
    std::string lang_lower  = (lang == "c") ? "c" : "cxx";  // for check_c_source_compiles / check_cxx_source_compiles
    std::string standard    = (lang == "c") ? "11" : "17";
    std::string main_file   = (lang == "c") ? "src/main.c" : "src/main.cpp";
    std::string lang_label  = (lang == "c") ? "C" : "C++";

    std::cout << "Creating " << lang_label << " project: " << project_name << "\n";

    try {
        // 5. Create src/ directory
        fs::create_directories(project_path / "src");

        // 6. Write CMakeLists.txt from embedded template
        std::string cmake_content = replace_all(
            std::string(cplan::templates::CMAKELISTS_TEMPLATE),
            project_name, lang_cmake, standard, main_file, lang_lower);
        {
            std::ofstream out(project_path / "CMakeLists.txt");
            out << cmake_content;
        }

        // 7. Write main.c or main.cpp from embedded template
        std::string_view main_template = (lang == "c")
            ? cplan::templates::MAIN_C_TEMPLATE
            : cplan::templates::MAIN_CPP_TEMPLATE;
        std::string main_content = replace_all(
            std::string(main_template),
            project_name, lang_cmake, standard, main_file, lang_lower);
        {
            std::ofstream out(project_path / main_file);
            out << main_content;
        }

        // 8. Success
        std::cout << "Project created: " << fs::absolute(project_path) << "\n";
        std::cout << "\nNext steps:\n";
        std::cout << "  cd " << project_name << "\n";
        std::cout << "  cplan build\n";
        std::cout << "  cplan run\n";

        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}

int new_here(const std::string& lang) {
    // 1. Validate language
    if (lang != "c" && lang != "cpp") {
        std::cerr << "Error: Language must be 'c' or 'cpp'\n";
        return 1;
    }

    // 2. Check CMakeLists.txt doesn't already exist
    if (fs::exists("CMakeLists.txt")) {
        std::cerr << "Error: CMakeLists.txt already exists. Use 'cplan update' instead.\n";
        return 1;
    }

    // 3. Project name = current directory name
    std::string project_name = fs::current_path().filename().string();

    // 4. Compute template variables
    std::string lang_cmake  = (lang == "c") ? "C" : "CXX";
    std::string lang_lower  = (lang == "c") ? "c" : "cxx";
    std::string standard    = (lang == "c") ? "11" : "17";
    std::string main_file   = (lang == "c") ? "src/main.c" : "src/main.cpp";
    std::string lang_label  = (lang == "c") ? "C" : "C++";

    std::cout << "Initializing " << lang_label << " project in current directory: " << project_name << "\n";

    try {
        // 5. Create src/ directory
        fs::create_directories("src");

        // 6. Write CMakeLists.txt
        std::string cmake_content = replace_all(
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

        // 7. Write main.c or main.cpp (skip if exists — don't overwrite user code)
        if (fs::exists(main_file)) {
            std::cout << "  -> " << main_file << " already exists, skipping\n";
        } else {
            std::string_view main_template = (lang == "c")
                ? cplan::templates::MAIN_C_TEMPLATE
                : cplan::templates::MAIN_CPP_TEMPLATE;
            std::string main_content = replace_all(
                std::string(main_template),
                project_name, lang_cmake, standard, main_file, lang_lower);
            {
                std::ofstream out(main_file);
                if (!out.is_open()) {
                    std::cerr << "Error: Cannot write " << main_file << "\n";
                    return 1;
                }
                out << main_content;
            }
        }

        // 8. Success
        std::cout << "Project initialized: " << fs::absolute(fs::current_path()) << "\n";
        std::cout << "\nNext steps:\n";
        std::cout << "  cplan parse\n";
        std::cout << "  cplan build\n";
        std::cout << "  cplan run\n";

        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}

} // namespace cplan::commands
