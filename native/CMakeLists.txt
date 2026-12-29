cmake_minimum_required(VERSION 3.18)
project(fxcal)

set(CMAKE_CXX_STANDARD 17)

add_library(fxcal SHARED
    chams.cpp
)

target_include_directories(fxcal PRIVATE
    ${CMAKE_SOURCE_DIR}/include
)

target_link_libraries(fxcal PRIVATE
    log
    dl
)
