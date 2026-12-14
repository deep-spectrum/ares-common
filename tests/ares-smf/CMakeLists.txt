cmake_minimum_required(VERSION 3.14)
project(data_structure4_tests)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.zip
)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

set(CMAKE_CXX_STANDARD_INCLUDE_DIRECTORIES
        ${CMAKE_CXX_STANDARD_INCLUDE_DIRECTORIES}
        "${CMAKE_CURRENT_SOURCE_DIR}/../../include/common"
        CACHE INTERNAL "Submodule Global Headers")

enable_testing()

include_directories(../../include)

################################################
# Add test executables here
################################################

add_executable(
        smf_flat_test
        src/smf_flat_test.cpp
)
target_link_libraries(smf_flat_test GTest::gtest_main)

add_executable(
        smf_hierarchical_test
        src/smf_hierarchical_5_ancestor_test.cpp
        src/smf_hierarchical_test.cpp
)
target_link_libraries(smf_hierarchical_test GTest::gtest_main)

add_executable(
        smf_self_transition_test
        src/smf_self_transition_test.cpp
)
target_link_libraries(smf_self_transition_test GTest::gtest_main)

add_executable(
        smf_construction_test
        src/smf_construction.cpp
)
target_link_libraries(smf_construction_test GTest::gtest_main)

################################################
# Discover tests here
################################################

include(GoogleTest)
gtest_discover_tests(smf_flat_test)
gtest_discover_tests(smf_hierarchical_test)
gtest_discover_tests(smf_self_transition_test)
gtest_discover_tests(smf_construction_test)
