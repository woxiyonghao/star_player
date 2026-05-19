cmake_minimum_required(VERSION 3.14)
project(bgfx_demo)

include(FetchContent)

# 1. 声明 bgfx
FetchContent_Declare(
  bgfx_cmake
  GIT_REPOSITORY https://github.com/bkaradzic/bgfx.cmake.git
  GIT_TAG        master  
)
FetchContent_MakeAvailable(bgfx_cmake)

# 2. 声明 GLFW (用于创建窗口)
FetchContent_Declare(
  glfw
  GIT_REPOSITORY https://github.com/glfw/glfw.git
  GIT_TAG        3.4  # 使用稳定的 3.4 版本
)
FetchContent_MakeAvailable(glfw)

# 3. 创建可执行程序
add_executable(bgfx_demo main.cpp)

# 4. 链接库 (注意：macOS 顺便需要链接自带的 Cocoa、Metal 等图形框架)
target_link_libraries(bgfx_demo PRIVATE 
    bgfx bx bimg glfw
    "-framework Cocoa"
    "-framework Metal"
    "-framework QuartzCore"
    "-framework IOKit"
)