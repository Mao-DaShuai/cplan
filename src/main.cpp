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
  )" << prog << R"( new [project_name] [--lang c|cpp]    Create a new project (in current dir if no name)
  )" << prog << R"( build [--debug|--release] [--O<level>] [-G <gen>]  Build the project
  )" << prog << R"( run [--debug|--release] [--O<level>] [-G <gen>]    Build and run
  )" << prog << R"( parse [--path]                       Auto-detect dependencies and update CMakeLists, set Cmake prefix path
  )" << prog << R"( update --lang c|cpp                  Regenerate CMakeLists + main from latest template, then parse
  )" << prog << R"( clean                                Clean build artifacts
  )" << prog << R"( help                                 Show this help

Options:
  -G, --generator <name>   CMake generator (e.g. "MinGW Makefiles", "Ninja",
                            "Unix Makefiles", "NMake Makefiles")
  --lang c|cpp             Language for new/update commands
  --debug | --release      Build type (default: debug)
  --O<level>               Optimization level: --O0, --O1, --O2, --O3, --Os, --Og, --Ofast

Examples:
  cplan new myapp --lang cpp
  cplan new mylib --lang c
  cplan new --lang c                      # init in current directory
  cd myapp && cplan build
  cplan build --release
  cplan build --debug --O2
  cplan build --release --Os -G "MinGW Makefiles"
  cplan run --release
  cplan parse
  cplan parse --path "D:\YourLibPath01;D:\YourLibPath02"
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
        std::string package_path;
        cplan::commands::BuildConfig config;

        for (int i = 2; i < argc; i++) {
            std::string arg = argv[i];
            if ((arg == "-G" || arg == "--generator") && i + 1 < argc) {
                generator = argv[i + 1];
                i++;
            } else if (arg == "--release") {
                config.release = true;
            } else if (arg == "--debug") {
                config.release = false;
            } else if (arg.rfind("--O", 0) == 0 && arg.size() > 3) {
                // --O0, --O1, --O2, --O3, --Os, --Og, --Ofast
                config.opt_level = arg.substr(3);
            } else if (arg == "--path") {
                package_path = argv[i + 1];
                i++;
            }
        }

        return cplan::commands::build(generator, package_path, config);
    }
    else if (cmd == "run") {
        std::string generator;
        cplan::commands::BuildConfig config;

        for (int i = 2; i < argc; i++) {
            std::string arg = argv[i];
            if ((arg == "-G" || arg == "--generator") && i + 1 < argc) {
                generator = argv[i + 1];
                i++;
            } else if (arg == "--release") {
                config.release = true;
            } else if (arg == "--debug") {
                config.release = false;
            } else if (arg.rfind("--O", 0) == 0 && arg.size() > 3) {
                config.opt_level = arg.substr(3);
            }
        }

        return cplan::commands::run(generator, config);
    }
    else if (cmd == "parse") {
        std::string package_path;
        for (int i = 2; i < argc; i++) {
            if (std::string(argv[i]) == "--path" && i + 1 < argc) {
                package_path = argv[i + 1];
                i++;
            }
        }
        return cplan::commands::parse(package_path);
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
