#pragma once
#include <string>

namespace cplan::commands {
    int new_project(const std::string& name, const std::string& lang);
    int new_here(const std::string& lang);
    int build(const std::string& generator = "");
    int run(const std::string& generator = "");
    int clean();
    int parse();
    int update(const std::string& lang);
}
