function(private_tabby_set_flags target)
    if (CMAKE_BUILD_TYPE STREQUAL "Debug")
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O0 -DDEBUG")
        target_compile_definitions(${target} PUBLIC 
            TB_DEBUG 
        )
    endif()

    if (TB_PROFILE)
        target_compile_definitions(${target} PUBLIC 
            TRACY_ENABLE
            TB_PROFILE
        )
    endif()

    if (TB_RELATIVE_SAVE_PATH)
        target_compile_definitions(${target} PUBLIC TB_RELATIVE_SAVE_PATH)
    endif()

    if (TB_NETWORKING)
        target_compile_definitions(${target} PUBLIC TB_NETWORKING)
    endif()


endfunction()
