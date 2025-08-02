cmake_minimum_required(VERSION 3.22)
project(tabby VERSION 0.0.1 DESCRIPTION "Engine" LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Options
option(TB_PROFILE "Enable profiling" OFF)
option(TB_HEADLESS "Enable headless mode" OFF)
option(TB_NETWORKING "Enable networking" OFF)
option(TB_DIST "Enable distribution build" OFF)
option(TB_RELATIVE_SAVE_PATH "Saves will be in same directory of working directory" OFF)

include(cmake/flags.cmake)
include(cmake/3rd_party.cmake)
include(cmake/platform_specific.cmake)

# Project sources and headers
file(GLOB_RECURSE PROJECT_SOURCES 
    src/*.cpp
    src/*.h
    include/*.h
)

if (NOT TB_NETWORKING)
    list(FILTER PROJECT_SOURCES EXCLUDE REGEX ".*/networking/.*")
endif()

list(APPEND PROJECT_SOURCES
        vendor/stb/stb_image.h
        vendor/stb/stb_image.cpp
        )

add_library(${PROJECT_NAME} STATIC ${PROJECT_SOURCES})
target_include_directories(${PROJECT_NAME} PUBLIC src include)

    
private_tabby_link_dependencies(${PROJECT_NAME})
private_tabby_set_platform_specific_settings(${PROJECT_NAME})
private_tabby_set_flags(${PROJECT_NAME})

target_precompile_headers(${PROJECT_NAME} PRIVATE "src/tbpch.h")
