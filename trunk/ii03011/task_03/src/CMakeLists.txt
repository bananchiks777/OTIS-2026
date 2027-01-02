cmake_minimum_required(VERSION 3.14)
project(ii03011_task_03 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---- логика регулирования (всё, кроме main и тестов) ----
set(PID_LOGIC_SOURCES
    Input.cpp
    Model.cpp
    StabilityAnalyzer.cpp
    PidController.cpp
    Simulation.cpp)

add_library(ii03011_task_03_core STATIC ${PID_LOGIC_SOURCES})
target_include_directories(ii03011_task_03_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# флаги измерения покрытия есть только у GCC и Clang
if(NOT MSVC)
    target_compile_options(ii03011_task_03_core PRIVATE --coverage -O0)
    target_link_libraries(ii03011_task_03_core PUBLIC --coverage)
endif()

# ---- консольная программа ----
add_executable(ii03011_task_03_app main.cpp)
target_link_libraries(ii03011_task_03_app PRIVATE ii03011_task_03_core)

# ---- модульные тесты ----
include(FetchContent)
FetchContent_Declare(googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

set(PID_TEST_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/../test/test_models.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../test/test_stability.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../test/test_pid.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../test/test_simulation.cpp)

add_executable(ii03011_task_03_tests ${PID_TEST_SOURCES})
target_link_libraries(ii03011_task_03_tests PRIVATE
    ii03011_task_03_core
    GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(ii03011_task_03_tests DISCOVERY_MODE PRE_TEST)
