cmake_minimum_required(VERSION 3.20)
project(SAW LANGUAGES CXX VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Export compile_commands.json for IDE tooling
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(SAW_USE_FETCHCONTENT_RAYLIB "Force FetchContent raylib (static, ideal for CI/release)" OFF)

if(NOT SAW_USE_FETCHCONTENT_RAYLIB)
    find_package(raylib QUIET)
endif()
if(NOT raylib_FOUND)
    message(STATUS "raylib not found locally — fetching raylib 6.2 via FetchContent...")
    include(FetchContent)
    set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        raylib
        GIT_REPOSITORY https://github.com/raysan5/raylib.git
        GIT_TAG 6.2
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(raylib)
endif()

set(SAW_SOURCES
    src/main.cpp
    src/engine/audio.cpp
    src/world/level.cpp
    src/entities/player.cpp
    src/entities/world_objects.cpp
    src/entities/enemies.cpp
    src/systems/save.cpp
    src/game/overworld.cpp
)

if(WIN32)
    # Hide the console window on Windows and embed SAW.ico + version info
    add_executable(saw WIN32 ${SAW_SOURCES} packaging/saw_windows.rc)
    target_link_options(saw PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/ENTRY:mainCRTStartup>)
    target_compile_definitions(saw PRIVATE $<$<CXX_COMPILER_ID:MSVC>:_CRT_SECURE_NO_WARNINGS>)
else()
    add_executable(saw ${SAW_SOURCES})
endif()

target_include_directories(saw PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(saw PRIVATE raylib)

if(APPLE)
    target_link_libraries(saw PRIVATE
        "-framework IOKit"
        "-framework Cocoa"
        "-framework OpenGL"
    )
endif()

if(MSVC)
    target_compile_options(saw PRIVATE /W4 /permissive-)
else()
    target_compile_options(saw PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Nice output name
set_target_properties(saw PROPERTIES
    OUTPUT_NAME "SAW"
)
