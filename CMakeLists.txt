cmake_minimum_required(VERSION 4.5)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

project(meowing LANGUAGES CXX)

add_executable(meowww src/main.cpp)
target_sources(meowww PRIVATE FILE_SET CXX_MODULES FILES src/programImpl.cpp)

if(WIN32)
    target_link_libraries(meowww PRIVATE shell32)
endif()
