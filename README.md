# cplan — C/C++ Project Scaffolder & Build Wrapper

A single, zero-dependency CLI tool that creates, builds, and runs C/C++ projects powered by CMake. Works on Windows, Linux, and macOS.

## Quick Start

```bash
# 1. Build cplan itself (requires CMake 3.15+ and a C++17 compiler)
cmake -B build && cmake --build build --parallel

# 2. (Optional) Add to PATH
#    Copy build/cplan[.exe] to a directory on your PATH.

# 3. Create and run a project
cplan new myapp --lang cpp
cd myapp
cplan build
cplan run
```

## Commands

| Command | Description |
|---------|-------------|
| `cplan new <name> --lang c\|cpp` | Scaffold a new C or C++ project |
| `cplan build` | Configure and compile (CMake) |
| `cplan run` | Build and execute the binary |
| `cplan clean` | Delete the `build/` directory |
| `cplan help` | Show usage help |

## Generated Project Structure

```
myapp/
├── CMakeLists.txt      # Cross-platform, C & C++ unified
├── src/
│   └── main.c          # or main.cpp
└── build/              # Created by 'cplan build'
```

## CMakeLists.txt Features

- **Cross-platform warnings:** `-Wall -Wextra -Werror` (GCC/Clang) or `/W4 /WX` (MSVC)
- **AddressSanitizer:** Enabled by default on GCC/Clang; auto-disabled on MSVC
- **C11 / C++17** standards enforced
- **No external dependencies** — compiles out of the box

Disable ASan: `cmake -B build -DENABLE_ASAN=OFF`

## Requirements

- **CMake 3.15+** ([download](https://cmake.org))
- **C++17 compiler** (GCC 8+, Clang 7+, MSVC 2019 16.8+, or Apple Clang 11+)
- **Windows/Linux/macOS**

## Build from Source

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
# Binary: build/cplan (or build/cplan.exe on Windows)
```

## License

MIT
