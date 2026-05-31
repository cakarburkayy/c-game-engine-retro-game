cmake_minimum_required(VERSION 3.15)

# Set policy to handle file paths correctly
cmake_policy(SET CMP0003 NEW)

project(VisSoldat VERSION 0.1.0 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Raylib configuration - use relative path
set(RAYLIB_VERSION "5.5")
set(RAYLIB_PATH "raylib")

# Check if Raylib exists - use absolute path for check only
if(NOT EXISTS "${CMAKE_SOURCE_DIR}/${RAYLIB_PATH}")
    message(FATAL_ERROR "Raylib not found. Please download Raylib 5.5 and place it in the project root.")
endif()

# Set encoding for Windows
if(WIN32)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -finput-charset=UTF-8 -fexec-charset=UTF-8")
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -finput-charset=UTF-8 -fexec-charset=UTF-8")
endif()

# Include directories - use relative paths
include_directories(
    include
    ${RAYLIB_PATH}/src
    ${RAYLIB_PATH}/src/external
    ${RAYLIB_PATH}/src/external/glfw/include
    ${RAYLIB_PATH}/src/external/glfw/deps/mingw
)

# Source files - use relative paths to avoid encoding issues
set(SOURCES
    src/main.cpp
    src/Game.cpp
    src/Player.cpp
    src/Enemy.cpp
    src/Weapon.cpp
    src/Dungeon.cpp
    src/Boss.cpp
    src/SkillSystem.cpp
    src/ParticleSystem.cpp
# src/AudioManager.cpp  # Temporarily disabled: requires raudio.c
    src/Settings.cpp
    src/Logger.cpp
)

# Raylib sources - use relative paths
file(GLOB RAYLIB_CORE_SOURCES
    "${RAYLIB_PATH}/src/rcore.c"
    "${RAYLIB_PATH}/src/rshapes.c"
    "${RAYLIB_PATH}/src/rtextures.c"
    "${RAYLIB_PATH}/src/rtext.c"
    "${RAYLIB_PATH}/src/rmodels.c"
# "${RAYLIB_PATH}/src/raudio.c"  # Excluded: Windows API conflicts
    "${RAYLIB_PATH}/src/utils.c"
    "${RAYLIB_PATH}/src/rglfw.c"
)

set(RAYLIB_SOURCES
    ${RAYLIB_CORE_SOURCES}
)

# Exclude examples and tests
list(FILTER RAYLIB_SOURCES EXCLUDE REGEX ".*examples.*")
list(FILTER RAYLIB_SOURCES EXCLUDE REGEX ".*test.*")

# Executable
add_executable(${PROJECT_NAME} ${SOURCES} ${RAYLIB_SOURCES})

# Compiler options
if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /W4)
    target_compile_definitions(${PROJECT_NAME} PRIVATE PLATFORM_DESKTOP GRAPHICS_API_OPENGL_33)
else()
    target_compile_options(${PROJECT_NAME} PRIVATE 
        -Wall -Wextra 
        -Wno-unused-parameter 
        -Wno-unused-function 
        -Wno-sign-compare
        -Wno-reorder
    )
    target_compile_definitions(${PROJECT_NAME} PRIVATE PLATFORM_DESKTOP GRAPHICS_API_OPENGL_33)
endif()

# Set C standard for Raylib C files
set_source_files_properties(${RAYLIB_SOURCES} PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
)

# Link libraries
if(WIN32)
    target_link_libraries(${PROJECT_NAME} 
        winmm 
        opengl32 
        gdi32 
        user32 
        dinput8 
        dxguid
    )
endif()

if(APPLE)
    target_link_libraries(${PROJECT_NAME} 
        "-framework IOKit"
        "-framework Cocoa"
        "-framework OpenGL"
    )
endif()

if(UNIX AND NOT APPLE)
    target_link_libraries(${PROJECT_NAME} 
        pthread
        dl
        m
        X11
    )
endif()

# Debug/Release configurations
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    target_compile_definitions(${PROJECT_NAME} PRIVATE DEBUG_MODE=1)
    message(STATUS "Building in Debug mode")
else()
    target_compile_definitions(${PROJECT_NAME} PRIVATE DEBUG_MODE=0)
    message(STATUS "Building in Release mode")
endif()

# Output directory
set_target_properties(${PROJECT_NAME} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
