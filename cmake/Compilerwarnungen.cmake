# ==============================================================================
# Compilerwarnungen.cmake
#
# Stellt zwei INTERFACE-Ziele bereit, die jedes Projektziel PRIVATE einbindet:
#   deutsch_warnungen  – einheitlicher, strenger Warnungssatz für GCC (und Clang)
#   deutsch_sanitizer  – optional ASan/UBSan im Debug-Build (DEUTSCH_SANITIZER)
# ==============================================================================

add_library(deutsch_warnungen INTERFACE)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(deutsch_warnungen INTERFACE
        -Wall
        -Wextra
        -Wpedantic
        -Wshadow
        -Wconversion
        -Wsign-conversion
        -Wold-style-cast
        -Wcast-align
        -Wunused
        -Woverloaded-virtual
        -Wnon-virtual-dtor
        -Wnull-dereference
        -Wdouble-promotion
        -Wformat=2
        -Wimplicit-fallthrough
    )
    if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        target_compile_options(deutsch_warnungen INTERFACE
            -Wmisleading-indentation
            -Wduplicated-cond
            -Wduplicated-branches
            -Wlogical-op
            -Wuseless-cast
        )
    endif()
    if(DEUTSCH_WARNUNGEN_ALS_FEHLER)
        target_compile_options(deutsch_warnungen INTERFACE -Werror)
    endif()
endif()

add_library(deutsch_sanitizer INTERFACE)

if(DEUTSCH_SANITIZER AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(deutsch_sanitizer INTERFACE
        $<$<CONFIG:Debug>:-fsanitize=address,undefined -fno-omit-frame-pointer>)
    target_link_options(deutsch_sanitizer INTERFACE
        $<$<CONFIG:Debug>:-fsanitize=address,undefined>)
endif()
