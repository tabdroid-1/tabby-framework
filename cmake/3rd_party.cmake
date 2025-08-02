set(SDL_SHARED ON CACHE BOOL "Build a shared version of the library" FORCE)
set(SDL_STATIC OFF CACHE BOOL "Build a static version of the library" FORCE)
set(SDL_TEST OFF CACHE BOOL "Build the SDL2_test library" FORCE)

set(ENKITS_BUILD_C_INTERFACE OFF CACHE BOOL "Build C interface" FORCE)
set(ENKITS_BUILD_EXAMPLES OFF CACHE BOOL "Build example applications" FORCE)

set(SPDLOG_HEADER_ONLY OFF CACHE BOOL "" FORCE)

set(SHADERC_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)
set(GLSLANG_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)
set(SHADERC_SKIP_INSTALL ON CACHE BOOL "" FORCE)
set(SHADERC_SKIP_TESTS ON CACHE BOOL "" FORCE)
set(SHADERC_SKIP_EXAMPLES ON CACHE BOOL "" FORCE)
set(SHADERC_SKIP_COPYRIGHT_CHECK ON CACHE BOOL "" FORCE)
set(SHADERC_ENABLE_WERROR_COMPILE OFF CACHE BOOL "" FORCE)
set(ENABLE_OPT OFF CACHE BOOL "" FORCE)

set(VMA_ENABLE_INSTALL OFF CACHE BOOL "Install VulkanMemoryAllocator" FORCE)

set(KTX_FEATURE_TESTS OFF CACHE BOOL "" FORCE)
set(KTX_FEATURE_TOOLS OFF CACHE BOOL "" FORCE)


set(SPIRV_CROSS_CLI ON CACHE BOOL "Build the CLI binary. Requires SPIRV_CROSS_STATIC." FORCE)
set(SPIRV_CROSS_ENABLE_TESTS OFF CACHE BOOL "Enable SPIRV-Cross tests." FORCE)
set(SPIRV_CROSS_ENABLE_CPP ON CACHE BOOL "Enable C++ target support." FORCE)
set(SPIRV_CROSS_ENABLE_REFLECT ON CACHE BOOL "Enable JSON reflection target support." FORCE)
set(SPIRV_CROSS_ENABLE_C_API OFF CACHE BOOL "Enable C API wrapper support in static library." FORCE)
set(SPIRV_CROSS_ENABLE_UTIL ON CACHE BOOL "Enable util module support." FORCE)
set(SPIRV_CROSS_SKIP_INSTALL ON CACHE BOOL "Skips installation targets" FORCE)

# set(BUILD_SHARED_LIBS OFF CACHE BOOL "Build shared libraries" FORCE)

set(VENDOR_DIR ${CMAKE_SOURCE_DIR}/vendor)


# Link dependencies to the target
function(private_tabby_link_dependencies target)


    add_subdirectory(vendor/SPIRV-Cross)
    add_subdirectory(vendor/shaderc)
    add_subdirectory(vendor/enkiTS)
    add_subdirectory(vendor/spdlog)
    add_subdirectory(vendor/tracy)
    add_subdirectory(vendor/imgui)
    add_subdirectory(vendor/glm)
    add_subdirectory(vendor/SDL)
    add_subdirectory(vendor/ktx)

    target_include_directories(${target} PRIVATE vendor/VulkanMemoryAllocator/include) 
    target_include_directories(${target} PRIVATE vendor/steamaudio/include) 
    target_include_directories(${target} PRIVATE vendor/fastgltf/include) 
    target_include_directories(${target} PRIVATE vendor/SPIRV-Reflect) 
    target_include_directories(${target} PRIVATE vendor/SPIRV-Cross) 
    target_include_directories(${target} PRIVATE vendor/SDL/include) 
    target_include_directories(${target} PRIVATE vendor/ktx/include) 
    target_include_directories(${target} PRIVATE vendor/enkiTS/src) 
    target_include_directories(${target} PRIVATE vendor/glad) 
    target_include_directories(${target} PRIVATE vendor/stb) 

    target_include_directories(${target} PUBLIC vendor/shaderc/libshaderc/include) 
    target_include_directories(${target} PUBLIC vendor/spdlog/include) 
    target_include_directories(${target} PUBLIC vendor/nlohmann) 
    target_include_directories(${target} PUBLIC vendor/imgui) 
    target_include_directories(${target} PUBLIC vendor/tracy) 
    target_include_directories(${target} PUBLIC vendor/glm) 

    if(TB_NETWORKING)
        add_subdirectory(vendor/GameNetworkingSockets)

        target_include_directories(${target} PUBLIC vendor/GameNetworkingSockets/include) 

        target_link_libraries(${target} PRIVATE 
            GameNetworkingSockets::shared
        )

    endif()

    target_link_libraries(${target} PRIVATE
        spirv-cross-core
        spirv-cross-glsl
        spirv-cross-hlsl
        spirv-cross-cpp
        SDL3::SDL3
        shaderc
        enkiTS
        tracy
        imgui
        glm
        ktx
    )

endfunction()
