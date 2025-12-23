cmake_minimum_required(VERSION 3.16)
project(ThreadSafeLRUCache VERSION 1.0.0 LANGUAGES CXX)

# Set C++ standard to C++17 (required for std::optional, structured bindings)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Add compiler flags for optimization and debugging
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -pedantic")
set(CMAKE_CXX_FLAGS_DEBUG "-g -O0")
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG")

# Default to Release build if not specified
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Find required packages
find_package(Threads REQUIRED)

# Source files for main benchmark executable
add_executable(lru_benchmark 
    src/benchmark.cpp
)

# Link libraries
target_link_libraries(lru_benchmark 
    PRIVATE 
    Threads::Threads
)

# Include directories
target_include_directories(lru_benchmark 
    PRIVATE 
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# Enable testing
enable_testing()

# Add tests executable (if using Google Test or similar)
add_executable(lru_tests
    tests/test_cache.cpp
)

target_link_libraries(lru_tests
    PRIVATE
    Threads::Threads
)

target_include_directories(lru_tests
    PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

add_test(NAME LRUCacheTests COMMAND lru_tests)

# Print build information
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Compiler: ${CMAKE_CXX_COMPILER}")
