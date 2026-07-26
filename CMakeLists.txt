cmake_minimum_required(VERSION 3.16)
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()
project(bom_cpp_parser CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

add_compile_options(-Wall -Wextra)

# ---- Core library: the parser + rollup logic, no CLI dependency ----
add_library(bom_core
    src/BomParser.cpp
    src/BomTree.cpp
)
target_include_directories(bom_core PUBLIC include)

# ---- CLI executable ----
add_executable(bom_cli apps/main.cpp)
target_link_libraries(bom_cli PRIVATE bom_core)

# ---- Tests (GoogleTest, fetched automatically) ----
option(BOM_BUILD_TESTS "Build the GoogleTest unit tests" ON)

if(BOM_BUILD_TESTS)
    include(FetchContent)
    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
    )
    # Keep GoogleTest's own runtime settings from leaking into this project.
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    enable_testing()

    add_executable(bom_tests
        tests/BomParserTests.cpp
        tests/BomTreeTests.cpp
    )
    target_link_libraries(bom_tests PRIVATE bom_core GTest::gtest_main)

    include(GoogleTest)
    gtest_discover_tests(bom_tests)
endif()
