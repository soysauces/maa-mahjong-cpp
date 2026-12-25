cmake_minimum_required(VERSION 3.24)
project(maa_mahjong_cpp VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(MAA_MAHJONG_BUILD_TESTS "Build unit tests" ON)
option(MAA_MAHJONG_ENABLE_MAA "Enable MaaFramework integration" OFF)

add_library(maa_mahjong_core
    src/turn_controller.cpp
    src/hand.cpp
    src/shanten.cpp
    src/strategy.cpp
    src/vision_decode.cpp
    src/vision.cpp
    src/platform.cpp
    src/task_graph.cpp
    src/task_runner.cpp
)
target_include_directories(maa_mahjong_core PUBLIC include)
target_compile_features(maa_mahjong_core PUBLIC cxx_std_20)

if (WIN32)
    target_link_libraries(maa_mahjong_core PRIVATE user32 gdi32)
endif()

if (MSVC)
    target_compile_options(maa_mahjong_core PRIVATE /W4 /permissive-)
else()
    target_compile_options(maa_mahjong_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(maa_mahjong_cli src/main.cpp)
target_link_libraries(maa_mahjong_cli PRIVATE maa_mahjong_core)

if (MAA_MAHJONG_BUILD_TESTS)
    enable_testing()
    add_executable(maa_mahjong_tests tests/test_core.cpp)
    target_link_libraries(maa_mahjong_tests PRIVATE maa_mahjong_core)
    add_test(NAME maa_mahjong_tests COMMAND maa_mahjong_tests)
endif()

if (MAA_MAHJONG_ENABLE_MAA)
    target_compile_definitions(maa_mahjong_core PUBLIC MAA_MAHJONG_ENABLE_MAA=1)
endif()
