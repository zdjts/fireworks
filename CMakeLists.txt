# CMake 最低版本要求
cmake_minimum_required(VERSION 3.15)

# 项目名称
project(AdvancedShadowsSSAO)

# 设置 C++ 标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# -----------------------------------------------------------------
# 依赖项管理 (VCPKG)
# -----------------------------------------------------------------
# 查找 vcpkg 安装的包。 find_package 会自动被 vcpkg 的 CMAKE_TOOLCHAIN_FILE 引导
# -----------------------------------------------------------------
find_package(OpenGL REQUIRED)
find_package(glfw3 REQUIRED)
find_package(glad REQUIRED)
find_package(assimp REQUIRED)
find_package(glm REQUIRED)

message(STATUS "Found OpenGL: ${OpenGL_GL_PREFERENCE}")
message(STATUS "Found GLFW3: ${glfw3_VERSION}")
message(STATUS "Found GLAD: ${glad_VERSION}")
message(STATUS "Found Assimp: ${assimp_VERSION}")

# -----------------------------------------------------------------
# 依赖项管理 (Vendor - 本地)
# -----------------------------------------------------------------
# 将 vendor 目录添加到头文件搜索路径
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/vendor)

# -----------------------------------------------------------------
# 源码与可执行文件
# -----------------------------------------------------------------
# 定义你的可执行文件
add_executable(main 
    src/main.cpp
    src/ParticleSystem.cpp
)
file(COPY res DESTINATION ${CMAKE_CURRENT_BINARY_DIR})

# 添加 include 目录，以便 #include "include/MyClass.h"
target_include_directories(main PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src/include)

# -----------------------------------------------------------------
# 链接库
# -----------------------------------------------------------------
# 链接 vcpkg 找到的库
target_link_libraries(
  main
  PRIVATE glad::glad # GLAD
          assimp::assimp # ASSIMP
          glfw # GLFW3
          OpenGL::GL # OpenGL
)

# 链接本地的 header-only 库
file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/res
     DESTINATION ${CMAKE_CURRENT_BINARY_DIR})
