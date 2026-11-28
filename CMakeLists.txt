cmake_minimum_required(VERSION 3.16)

# 项目名 mini_lsm，语言 C++（CXX）
project(mini_lsm LANGUAGES CXX)

# 使用 C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 默认 Debug 构建
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Debug)
endif()

# 打开全部警告 + 调试信息
add_compile_options(-Wall -Wextra -Wpedantic -g)

# ── 可执行目标 ──
# W1：跳表测试
add_executable(skiplist_test src/skiplist_test.cpp)
target_include_directories(skiplist_test PRIVATE include)

# 后续模块在这里继续添加：
# add_executable(wal_test src/wal_test.cpp)
# add_executable(sstable_test src/sstable_test.cpp)
# add_executable(kv_server src/main.cpp)
