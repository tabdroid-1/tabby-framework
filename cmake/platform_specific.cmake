function(private_tabby_set_platform_specific_settings target)
    if(${CMAKE_SYSTEM_NAME} STREQUAL "Windows")
        message(STATUS "Configuring for Windows")

        if(MINGW)
            target_link_options(${target} PRIVATE -static)
            if(TB_DIST)
                target_link_options(${target} PRIVATE -mwindows)
            else()
                target_link_options(${target} PRIVATE -mconsole)
            endif()
        elseif(MSVC)
            target_compile_options(${target} PRIVATE /W4)
            target_link_libraries(${target} PRIVATE ws2_32 iphlpapi)
        endif()

    elseif(${CMAKE_SYSTEM_NAME} STREQUAL "Linux")
        message(STATUS "Configuring for Linux")
        find_package(Vulkan REQUIRED)

        target_compile_definitions(${target} PRIVATE WL_EGL_PLATFORM=1)
        target_link_options(${target} PRIVATE -ludev)

        if(Vulkan_INCLUDE_DIRS)
            message("Using Vulkan_INCLUDE_DIRS from FindVulkan module")
            target_include_directories(${PROJECT_NAME} PRIVATE ${Vulkan_INCLUDE_DIRS}) 
        elseif(DEFINED ENV{VULKAN_SDK})
            message("Using VULKAN_SDK environment variable")
            target_include_directories(${PROJECT_NAME} PRIVATE $ENV{VULKAN_SDK}/include) 
        else()
            message(FATAL_ERROR "Vulkan SDK not found." )
        endif()

        target_link_libraries(${target} PRIVATE
            Vulkan::Vulkan
            wayland-egl 
            spdlog  
            X11
            )

        if(CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64")
            target_compile_options(${PROJECT_NAME} PUBLIC -m64)
        elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "i686")
            target_compile_options(${PROJECT_NAME} PUBLIC -m32)
        elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "aarch64")
        endif()

    elseif(${CMAKE_SYSTEM_NAME} STREQUAL "Darwin")
        message(STATUS "Configuring for macOS")
        find_package(Vulkan REQUIRED)

        if(Vulkan_INCLUDE_DIRS)
            message("Using Vulkan_INCLUDE_DIRS from FindVulkan module")
            target_include_directories(${PROJECT_NAME} PRIVATE ${Vulkan_INCLUDE_DIRS}) 
        elseif(DEFINED ENV{VULKAN_SDK})
            message("Using VULKAN_SDK environment variable")
            target_include_directories(${PROJECT_NAME} PRIVATE $ENV{VULKAN_SDK}/include) 
        else()
            message(FATAL_ERROR "Vulkan SDK not found." )
        endif()

        add_definitions(-DVK_USE_PLATFORM_IOS_MVK)
        add_definitions(-DVK_USE_PLATFORM_MACOS_MVK)
        add_definitions(-DVK_USE_PLATFORM_METAL_EXT)

        target_link_libraries(${target} PRIVATE 
                spdlog
                Vulkan::Vulkan
                "-framework QuartzCore" 
                "-framework Metal" 
                "-framework Foundation" 
                "-framework IOSurface" 
                "-framework CoreGraphics" 
                "-framework IOKit" 
                "-framework AppKit" 
                )
    elseif(${CMAKE_SYSTEM_NAME} STREQUAL "iOS")
        message(STATUS "Configuring for iOS")
        target_link_libraries(${target} PRIVATE "-framework UIKit")

    elseif(${CMAKE_SYSTEM_NAME} STREQUAL "Android")
        message(STATUS "Configuring for Android")

        target_link_libraries(${target} PUBLIC 
            android 
            # vulkan 
            GLESv2
            spdlog  
            log 
            EGL 
        )

        target_compile_definitions(${target} PUBLIC 
            VK_NO_PROTOTYPES
            VK_USE_PLATFORM_ANDROID_KHR
        )

        if(CMAKE_ANDROID_ARCH_ABI STREQUAL "arm64-v8a")
        elseif(CMAKE_ANDROID_ARCH_ABI STREQUAL "armeabi-v7a")
        elseif(CMAKE_ANDROID_ARCH_ABI STREQUAL "x86")
        elseif(CMAKE_ANDROID_ARCH_ABI STREQUAL "x86_64")
        else()
            message(WARNING "Unknown Android architecture: ${CMAKE_ANDROID_ARCH_ABI}")
        endif()

    elseif(${CMAKE_SYSTEM_NAME} STREQUAL "Emscripten")
        message(STATUS "Configuring for Emscripten")
        target_link_libraries(${target} PRIVATE SDL2 websocket)
        target_link_options(${target} PRIVATE -s USE_WEBGL2=1)
    endif()
endfunction()
