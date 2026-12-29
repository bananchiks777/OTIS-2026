cmake_minimum_required(VERSION 3.14)
project(task_02 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

get_filename_component(ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)

add_library(task_02_core
    Input.cpp
    Model.cpp
    StabilityAnalyzer.cpp
)

target_include_directories(task_02_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_compile_options(task_02_core PRIVATE --coverage -O0)
    target_link_options(task_02_core PUBLIC --coverage)
endif()

add_executable(task_02_app main.cpp)
target_link_libraries(task_02_app PRIVATE task_02_core)

include(FetchContent)

FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(task_02_unit_tests
    ${ROOT}/test/test_models.cpp
    ${ROOT}/test/test_stability.cpp
)

target_link_libraries(task_02_unit_tests
    PRIVATE task_02_core GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(task_02_unit_tests)