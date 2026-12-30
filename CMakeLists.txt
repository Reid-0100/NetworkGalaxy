cmake_minimum_required(VERSION 3.20)

project(NetworkGalaxy LANGUAGES C CXX)

# C++20
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Raylib
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

set(RAYLIB_DIR "" CACHE PATH "Path to raylib source directory")

add_subdirectory(
    "${RAYLIB_DIR}"
    "${CMAKE_BINARY_DIR}/raylib-build"
)

# Network Galaxy
add_executable(NetworkGalaxy
    src/main.cpp
    src/NetworkMonitor.cpp
    src/GalaxyRenderer.cpp
    src/NetworkWorker.cpp
)

target_include_directories(NetworkGalaxy PRIVATE include)

# Link libraries
target_link_libraries(NetworkGalaxy PRIVATE
    raylib
    iphlpapi
    ws2_32
)


# Copy application assets after building
add_custom_command(
    TARGET NetworkGalaxy
    POST_BUILD

    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:NetworkGalaxy>/assets"

    COMMENT "Copying application assets..."
    VERBATIM
)
