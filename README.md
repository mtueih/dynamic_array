# dynamic_array

[![C Standard](https://img.shields.io/badge/C-C99/C11/C17/C23-blue.svg)](https://zh.cppreference.com/c)
[![CMake](https://img.shields.io/badge/CMake-3.21+-green.svg)](https://cmake.org/)
[![GitHub License](https://img.shields.io/github/license/mtueih/dynamic_array)](LICENSE)
[![CMake: Build & Test](https://github.com/mtueih/dynamic_array/actions/workflows/cmake-build-and-test.yml/badge.svg)](https://github.com/mtueih/dynamic_array/actions/workflows/cmake-build-and-test.yml)

## 安装

**环境要求**：

- CMake 3.21 或更高版本。

**依赖**：

- 本库没有运行时依赖。
- 仅在构建测试时，由 [CPM.cmake](https://github.com/cpm-cmake/CPM.cmake) 自动下载 [Unity](https://github.com/ThrowTheSwitch/Unity)（测试框架，不会安装或导出给下游）。

```bash
# 克隆仓库。
git clone https://github.com/mtueih/dynamic_array.git
cd dynamic_array

# 创建构建目录。
mkdir build && cd build

# 配置并安装。
cmake .. -DDYNAMIC_ARRAY_INSTALL=ON -DBUILD_TESTING=OFF
cmake --build .
cmake --install .
```

### CPM.cmake

**环境要求**：

- [CPM.cmake](https://github.com/cpm-cmake/CPM.cmake)。

在 CMakeLists.txt 中添加以下内容：

```cmake
include(${PROJECT_SOURCE_DIR}/cmake/CPM.cmake)

CPMAddPackage(
	NAME dynamic_array
	GITHUB_REPOSITORY mtueih/dynamic_array
	GIT_TAG v1.0.1
	OPTIONS "DYNAMIC_ARRAY_INSTALL OFF" "BUILD_TESTING OFF"
)
```

## 使用

### CMake

在 `CMakeLists.txt` 中添加以下内容：

```cmake
find_package(dynamic_array REQUIRED)

target_link_libraries(your_target PRIVATE dynamic_array::dynamic_array)
```

### add_subdirectory

将本仓库作为子目录引入（作为子项目时不会构建测试）：

```cmake
add_subdirectory(path/to/dynamic_array)

target_link_libraries(your_target PRIVATE dynamic_array::dynamic_array)
```

### FetchContent

```cmake
include(FetchContent)

FetchContent_Declare(dynamic_array
	GIT_REPOSITORY https://github.com/mtueih/dynamic_array.git
	GIT_TAG        v1.0.1
)
FetchContent_MakeAvailable(dynamic_array)

target_link_libraries(your_target PRIVATE dynamic_array::dynamic_array)
```

### pkg-config

安装后可直接查询编译和链接参数：

```bash
pkg-config --cflags --libs dynamic_array
```

用于非 CMake 项目：

```bash
cc app.c $(pkg-config --cflags --libs dynamic_array) -o app
```

## 许可协议

本项目采用 [MIT 许可证](https://opensource.org/licenses/MIT) 授权——详情请参阅 [LICENSE](LICENSE) 文件。
