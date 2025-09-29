cmake_minimum_required(VERSION 3.10.0)
project(crc VERSION 0.1.0 LANGUAGES C CXX)

add_library(crc INTERFACE)
target_include_directories(crc INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})

include(CTest)
enable_testing()

