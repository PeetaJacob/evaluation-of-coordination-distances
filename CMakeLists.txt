cmake_minimum_required(VERSION 3.20)

project(p620_coordination_distance LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(
    P620_GTEST_ROOT
    "C:/Program Files/MATLAB/R2025b/sys/ros2/win64/ros2/src/gtest_vendor"
    CACHE PATH
    "Path to the local GoogleTest source tree"
)

if(NOT EXISTS "${P620_GTEST_ROOT}/src/gtest-all.cc")
    message(FATAL_ERROR "GoogleTest source not found at P620_GTEST_ROOT=${P620_GTEST_ROOT}")
endif()

add_library(
    p620_gtest
    "${P620_GTEST_ROOT}/src/gtest-all.cc"
)

target_include_directories(
    p620_gtest
    PUBLIC
    "${P620_GTEST_ROOT}/include"
    PRIVATE
    "${P620_GTEST_ROOT}"
)

add_library(
    p620_gtest_main
    "${P620_GTEST_ROOT}/src/gtest_main.cc"
)

target_link_libraries(
    p620_gtest_main
    PUBLIC
    p620_gtest
)

add_library(
    p620_mode1
    src/p620_propagation_mode_1.cpp
)

target_include_directories(
    p620_mode1
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

add_library(
    p620_mode2
    src/p620_rain_scatter_mode_2.cpp
)

target_include_directories(
    p620_mode2
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

add_library(
    p620_mode1_low_band
    src/p620_propagation_mode_1_low_band.cpp
)

target_include_directories(
    p620_mode1_low_band
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

add_library(
    p620_mode1_60_to_105
    src/p620_propagation_mode_1_60_to_105.cpp
)

target_include_directories(
    p620_mode1_60_to_105
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

add_library(
    p620_gis
    src/p620_gis_path_analysis.cpp
)

target_include_directories(
    p620_gis
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

add_library(
    p620_coordination_contour
    src/p620_coordination_contour.cpp
)

target_include_directories(
    p620_coordination_contour
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(
    p620_coordination_contour
    PUBLIC
    p620_gis
)

add_library(
    p620_itu_recommendation_data
    src/p620_itu_recommendation_data.cpp
)

target_include_directories(
    p620_itu_recommendation_data
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

add_executable(
    p620_api_usage_example
    examples/p620_api_usage_example.cpp
)

target_link_libraries(
    p620_api_usage_example
    PRIVATE
    p620_mode1
    p620_mode2
    p620_gis
    p620_coordination_contour
)

function(add_p620_gtest target_name source_file)
    add_executable(
        ${target_name}
        ${source_file}
    )

    target_link_libraries(
        ${target_name}
        PRIVATE
        p620_gtest_main
    )

    add_test(
        NAME ${target_name}
        COMMAND ${target_name}
    )
endfunction()

add_p620_gtest(
    p620_mode1_tests
    tests/p620_propagation_mode_1_tests.cpp
)

target_link_libraries(
    p620_mode1_tests
    PRIVATE
    p620_mode1
)

add_p620_gtest(
    p620_mode2_tests
    tests/p620_rain_scatter_mode_2_tests.cpp
)

target_link_libraries(
    p620_mode2_tests
    PRIVATE
    p620_mode2
)

add_p620_gtest(
    p620_mode1_low_band_tests
    tests/p620_propagation_mode_1_low_band_tests.cpp
)

target_link_libraries(
    p620_mode1_low_band_tests
    PRIVATE
    p620_mode1_low_band
)

add_p620_gtest(
    p620_mode1_60_to_105_tests
    tests/p620_propagation_mode_1_60_to_105_tests.cpp
)

target_link_libraries(
    p620_mode1_60_to_105_tests
    PRIVATE
    p620_mode1_60_to_105
)

add_p620_gtest(
    p620_gis_tests
    tests/p620_gis_path_analysis_tests.cpp
)

target_link_libraries(
    p620_gis_tests
    PRIVATE
    p620_gis
)

add_p620_gtest(
    p620_coordination_contour_tests
    tests/p620_coordination_contour_tests.cpp
)

target_link_libraries(
    p620_coordination_contour_tests
    PRIVATE
    p620_coordination_contour
)

add_p620_gtest(
    p620_itu_recommendation_data_tests
    tests/p620_itu_recommendation_data_tests.cpp
)

target_link_libraries(
    p620_itu_recommendation_data_tests
    PRIVATE
    p620_itu_recommendation_data
)

enable_testing()
