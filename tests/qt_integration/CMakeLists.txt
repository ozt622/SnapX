cmake_minimum_required(VERSION 3.21)
project(SnapX_QtTest LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network)

add_executable(qt_test main.cpp)

target_link_libraries(qt_test PRIVATE Qt6::Widgets Qt6::Network)

if(WIN32)
    set_target_properties(qt_test PROPERTIES WIN32_EXECUTABLE TRUE)
endif()
