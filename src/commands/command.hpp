#pragma once
#include <string>

namespace cplan::commands {

struct BuildConfig {
    bool release = false;       // true = Release, false = Debug
    std::string opt_level;      // e.g. "0", "2", "s", "g", "fast" (empty = use default)
};

int new_project(const std::string& name, const std::string& lang);
int new_here(const std::string& lang);
int build(const std::string& generator = "", const std::string& package_path = "", const BuildConfig& config = {});
int run(const std::string& generator = "", const BuildConfig& config = {});
int clean();
int parse(const std::string& package_path = "");
int update(const std::string& lang);
}
