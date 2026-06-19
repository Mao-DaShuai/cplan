#pragma once
#include <iostream>
#include <filesystem>

namespace fs = std::filesystem;

namespace cplan::commands {

int clean() {
    if (!fs::exists("build")) {
        std::cout << "Nothing to clean (no build/ directory)\n";
        return 0;
    }

    std::cout << "Cleaning build/ directory...\n";

    std::error_code ec;
    fs::remove_all("build", ec);
    if (ec) {
        std::cerr << "Error: " << ec.message() << "\n";
        return 1;
    }

    std::cout << "Clean complete!\n";
    return 0;
}

} // namespace cplan::commands
