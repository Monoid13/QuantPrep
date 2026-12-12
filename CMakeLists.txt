cmake_minimum_required(VERSION 3.21)

project(QuantPrep VERSION 1.15.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(QUANTPREP_BUILD_APP "Build the Qt Quick application" ON)
option(QUANTPREP_BUILD_TESTS "Build the core library unit tests" ON)

add_subdirectory(core)

if(QUANTPREP_BUILD_TESTS AND NOT ANDROID AND NOT IOS)
    enable_testing()
    add_subdirectory(tests)
endif()
add_subdirectory(poker)

if(QUANTPREP_BUILD_APP)
    add_subdirectory(app)
endif()
