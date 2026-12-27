cmake_minimum_required(VERSION 3.16)
project(MinecraftLite LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(GLFW_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/external/glfw")
set(GLAD_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/external/glad")

if(NOT EXISTS "${GLFW_SOURCE}/CMakeLists.txt")
    message(FATAL_ERROR "GLFW source not found. Expected: ${GLFW_SOURCE}")
endif()

if(NOT EXISTS "${GLAD_ROOT}/src/glad.c")
    message(FATAL_ERROR "GLAD source not found. Expected: ${GLAD_ROOT}")
endif()

set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
add_subdirectory("${GLFW_SOURCE}" "${CMAKE_BINARY_DIR}/glfw-build")

add_library(glad STATIC "${GLAD_ROOT}/src/glad.c")
target_include_directories(glad PUBLIC "${GLAD_ROOT}/include")

add_executable(minecraft_lite
    src/main.cpp
    src/platform.hpp
    src/math.hpp
    src/blocks.hpp
    src/assets.hpp
    src/chunk.hpp
    src/terrain.hpp
    src/world.hpp
    src/items.hpp
    src/rendering.hpp
    src/ui.hpp
    src/sky_time.hpp
    src/sky_shaders.hpp
    src/time_system.hpp
    src/sky_bodies.hpp
    src/sky_effects.hpp
    src/time_menu.hpp
    src/stb_image.cpp
)
target_link_libraries(minecraft_lite PRIVATE glfw glad opengl32 windowscodecs ole32)

if(MINGW)
    target_link_libraries(minecraft_lite PRIVATE gdi32)
    # Keep MinGW's GCC and C++ runtimes out of the user's DLL search path.
    target_link_options(minecraft_lite PRIVATE -static -static-libgcc -static-libstdc++)
endif()
