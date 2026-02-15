cmake_minimum_required(VERSION 3.14)
project(RobloxESP)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find OpenGL and GLFW
find_package(OpenGL REQUIRED)
find_package(glfw3 REQUIRED)

# Fetch ImGui
include(FetchContent)
FetchContent_Declare(
  imgui
  GIT_REPOSITORY https://github.com/ocornut/imgui
  GIT_TAG        v1.90
)
FetchContent_MakeAvailable(imgui)

# Include directories
include_directories(src)
include_directories(src/offsets)
include_directories(${imgui_SOURCE_DIR})
include_directories(${imgui_SOURCE_DIR}/backends)

# Source files
file(GLOB_RECURSE SOURCES "src/*.cpp" "src/*.c")

# Add ImGui sources
list(APPEND SOURCES
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_demo.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
)

# Create executable
add_executable(RobloxESP ${SOURCES})

# Link libraries
if(APPLE)
    target_link_libraries(RobloxESP
        PRIVATE
        glfw
        framework OpenGL
        framework Cocoa
        framework IOKit
        framework CoreVideo
        framework ApplicationServices
    )
elseif(WIN32)
    target_link_libraries(RobloxESP
        PRIVATE
        glfw
        opengl32
    )
endif()
