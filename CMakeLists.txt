cmake_minimum_required(VERSION 3.25)
project(tinyecs)

option(TINYECS_BUILD_TESTS "Build tinyecs tests" OFF)
option(TINYECS_BUILD_SAMPLES "Build tinyecs samples" OFF)

add_library(tinyecs INTERFACE)
target_include_directories(tinyecs INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)

if(TINYECS_BUILD_TESTS)
	add_subdirectory(tests)
endif()
if(TINYECS_BUILD_SAMPLES)
	add_subdirectory(samples)
endif()
