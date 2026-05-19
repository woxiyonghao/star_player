cmake_minimum_required(VERSION 3.14)
project(bgfx_demo)

include(FetchContent)

# 注意看这里：把哈希值改成了 master
FetchContent_Declare(
  bgfx_cmake
  GIT_REPOSITORY https://github.com/bkaradzic/bgfx.cmake.git
  GIT_TAG        master  
)

FetchContent_MakeAvailable(bgfx_cmake)

add_executable(bgfx_demo main.cpp)
target_link_libraries(bgfx_demo PRIVATE bgfx bx bimg)