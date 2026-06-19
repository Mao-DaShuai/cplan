#include <iostream>
#include <string>
#include <vector>
#include <cstring>
#include "commands/new.hpp"
#include "commands/build.hpp"
#include "commands/run.hpp"
#include "commands/clean.hpp"
#include "commands/parse.hpp"
#include "commands/update.hpp"

void print_usage(const char* prog) {
    std::cout << R"(
cplan - Modern C/C++ Project Scaffolder & Wrapper

Usage:
  )" << prog << R"( new [project_name] [--lang c|cpp]     Create a new project (in current dir if no name)
  )" << prog << R"( build [-G <generator>]              Build the project
  )" << prog << R"( run [-G <generator>]                Build and run
  )" << prog << R"( parse                                 Auto-detect dependencies and update CMakeLists
  )" << prog << R"( update --lang c|cpp                  Regenerate CMakeLists + main from latest template, then parse
  )" << prog << R"( clean                                 Clean build artifacts
  )" << prog << R"( help                                  Show this help

Options:
  -G, --generator <name>   CMake generator (e.g. "MinGW Makefiles", "Ninja",
                            "Unix Makefiles", "NMake Makefiles")
  --lang c|cpp             Language for new/update commands

Examples:
  cplan new myapp --lang cpp
  cplan new mylib --lang c
  cplan new --lang c                      # init in current directory
  cd myapp && cplan build
  cplan build -G "MinGW Makefiles"
  cplan run -G Ninja
  cplan parse
  cplan update --lang cpp
)";
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        print_usage(argv[0]);
        return 1;
    }

    std::string cmd = argv[1];

    if (cmd == "new") {
        std::string project_name;
        std::string lang = "cpp";

        // Parse arguments: project name and --lang flag
        for (int i = 2; i < argc; i++) {
            if (std::string(argv[i]) == "--lang" && i + 1 < argc) {
                lang = argv[i + 1];
                i++;
            } else if (argv[i][0] != '-') {
                project_name = argv[i];
            }
        }

        if (project_name.empty()) {
            // In-place init: use current directory as project root
            return cplan::commands::new_here(lang);
        } else {
            return cplan::commands::new_project(project_name, lang);
        }
    }
    else if (cmd == "build") {
        std::string generator;
        for (int i = 2; i < argc; i++) {
            if ((std::string(argv[i]) == "-G" || std::string(argv[i]) == "--generator") && i + 1 < argc) {
                generator = argv[i + 1];
                i++;
            }
        }
        return cplan::commands::build(generator);
    }
    else if (cmd == "run") {
        std::string generator;
        for (int i = 2; i < argc; i++) {
            if ((std::string(argv[i]) == "-G" || std::string(argv[i]) == "--generator") && i + 1 < argc) {
                generator = argv[i + 1];
                i++;
            }
        }
        return cplan::commands::run(generator);
    }
    else if (cmd == "parse") {
        return cplan::commands::parse();
    }
    else if (cmd == "update") {
        std::string lang = "cpp";
        for (int i = 2; i < argc; i++) {
            if (std::string(argv[i]) == "--lang" && i + 1 < argc) {
                lang = argv[i + 1];
                i++;
            }
        }
        return cplan::commands::update(lang);
    }
    else if (cmd == "clean") {
        return cplan::commands::clean();
    }
    else if (cmd == "help" || cmd == "-h" || cmd == "--help") {
        print_usage(argv[0]);
        return 0;
    }
    else {
        std::cerr << "Unknown command: " << cmd << "\n";
        print_usage(argv[0]);
        return 1;
    }
}
