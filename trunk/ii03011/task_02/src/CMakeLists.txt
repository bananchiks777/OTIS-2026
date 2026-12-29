cmake_minimum_required(VERSION 3.14)
project(task_02 CXX)
set(CMAKE_CXX_STANDARD 17)

# корень проекта (task_02) на уровень выше src
get_filename_component(ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)

add_library(core Input.cpp Model.cpp StabilityAnalyzer.cpp)
target_include_directories(core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_options(core PRIVATE --coverage -O0)
target_link_libraries(core PUBLIC --coverage)

add_executable(app main.cpp)
target_link_libraries(app core)

include(FetchContent)
FetchContent_Declare(googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()
add_executable(unit_tests
    ${ROOT}/test/test_models.cpp
    ${ROOT}/test/test_stability.cpp)
target_link_libraries(unit_tests core GTest::gtest_main)
include(GoogleTest)
gtest_discover_tests(unit_tests)