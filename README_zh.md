# cplan — C/C++ 项目脚手架与构建工具

一个零依赖的 CLI 工具，用于创建、构建和运行基于 CMake 的 C/C++ 项目。跨平台支持 Windows、Linux、macOS。

## 快速开始

```bash
# 1. 编译 cplan 本身（需要 CMake 3.15+ 和 C++17 编译器）
cmake -B build && cmake --build build --parallel

# 2. （可选）添加到 PATH
#    将 build/cplan[.exe] 复制到 PATH 中的某个目录

# 3. 创建并运行项目
cplan new myapp --lang cpp
cd myapp
cplan build
cplan run
```

## 命令

| 命令 | 说明 |
|------|------|
| `cplan new <名称> --lang c\|cpp` | 在子目录中创建新的 C 或 C++ 项目 |
| `cplan new --lang c\|cpp` | 在当前目录初始化项目 |
| `cplan build` | 执行 CMake 配置和编译 |
| `cplan run` | 编译并运行 |
| `cplan parse` | 自动检测依赖并更新 CMakeLists.txt |
| `cplan update --lang c\|cpp` | 从最新模板重新生成 CMakeLists.txt + main，然后重新解析 |
| `cplan clean` | 删除 `build/` 目录 |
| `cplan help` | 显示帮助信息 |

## 构建与运行选项

| 选项 | 说明 |
|------|------|
| `--debug` | Debug 构建（默认） |
| `--release` | Release 构建（`-DCMAKE_BUILD_TYPE=Release`） |
| `--O0` / `--O1` / `--O2` / `--O3` | 优化级别覆盖 |
| `--Os` / `--Og` / `--Ofast` | 尺寸 / 调试 / 快速数学优化 |
| `-G <生成器>` | CMake 生成器（如 `"MinGW Makefiles"`、`"Ninja"`、`"Unix Makefiles"`） |

示例：
```bash
cplan build --release --O2
cplan run --release
cplan build --debug -G "Ninja"
```

## 生成的项目结构

```
myapp/
├── CMakeLists.txt      # 跨平台，C/C++ 统一模板
├── src/
│   └── main.c          # 或 main.cpp
└── build/              # 由 'cplan build' 创建
```

## 自动依赖管理

`cplan parse` 扫描源文件中的 `#include` 指令并自动：

- 检测所有本地源文件和包含目录
- 识别第三方库（如 pthread、OpenSSL、Python、zlib、curl 等）
- 更新 `CMakeLists.txt` 中的源文件列表、包含路径和链接库
- 创建原 `CMakeLists.txt` 的 `.bak` 备份

```bash
# 在项目中添加新源文件或库之后：
cplan parse
cplan build
```

## CMakeLists.txt 特性

- **跨平台警告:** `-Wall -Wextra -Werror`（GCC/Clang）或 `/W4 /WX`（MSVC）
- **AddressSanitizer:** GCC/Clang 下默认开启；MSVC 下自动禁用
- **强制 C11 / C++17 标准**
- **无外部依赖** — 开箱即编译

禁用 ASan: `cmake -B build -DENABLE_ASAN=OFF`

## 环境要求

- **CMake 3.15+**（[下载](https://cmake.org)）
- **C++17 编译器**（GCC 8+、Clang 7+、MSVC 2019 16.8+、或 Apple Clang 11+）
- **Windows / Linux / macOS**

## 从源码编译

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
# 二进制文件: build/cplan（Windows 上为 build/cplan.exe）
```

## License

MIT