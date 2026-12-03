cmake_minimum_required(VERSION 3.20)

project(OOP_Labs LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(common)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/OOP1/src/main.cpp")
    add_subdirectory(OOP1)
endif()
add_subdirectory(OOP2)
add_subdirectory(OOP3)