#pragma once
#include <string>
#include <cstdlib>

namespace cplan::utils {

// Auto-detect the best CMake generator available on this system.
// Returns the user's explicit choice if non-empty, otherwise probes the
// environment and picks the best available option.
inline std::string resolve_generator(const std::string& explicit_gen) {
    if (!explicit_gen.empty()) {
        return explicit_gen;
    }

#ifdef _WIN32
    // On Windows, CMake defaults to NMake which is rarely available outside
    // a VS Developer Prompt. Prefer MinGW if GCC is on PATH.
    if (std::system("gcc --version >nul 2>&1") == 0 ||
        std::system("g++ --version >nul 2>&1") == 0) {
        return "MinGW Makefiles";
    }
#endif

    // Let CMake pick its default (NMake, Ninja, Unix Makefiles, Xcode, ...)
    return "";
}

} // namespace cplan::utils
