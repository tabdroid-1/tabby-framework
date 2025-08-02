cmake_minimum_required(VERSION 3.19)
project(tracy)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

file(GLOB_RECURSE PROJECT_SOURCES
        "TracyClient.cpp"
        "tracy/Tracy.hpp"
        )

list(APPEND PROJECT_SOURCES
        "tracy/TracyOpenGL.hpp"
        )

add_library(${PROJECT_NAME} STATIC
        ${PROJECT_SOURCES}
        )

if (TB_PROFILE)
    target_compile_definitions(${PROJECT_NAME} PUBLIC 
        TRACY_ENABLE
    )
endif()
