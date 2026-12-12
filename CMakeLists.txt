cmake_minimum_required(VERSION 3.16)
project(MyGame C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE MinSizeRel)
endif()

option(ENABLE_SANITIZERS "Build with ASan + UBSan (Linux/macOS, GCC/Clang)" OFF)

include(FetchContent)
FetchContent_Declare(raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG 5.5
    GIT_SHALLOW TRUE
    GIT_PROGRESS TRUE)
FetchContent_MakeAvailable(raylib)

# ---- Embed the piece sheet PNG as a generated C file (portable) ----
set(ASSET     "${CMAKE_CURRENT_SOURCE_DIR}/assets/chess_sheet.png")
set(ASSET_SRC "${CMAKE_CURRENT_BINARY_DIR}/chess_sheet_png.c")

add_custom_command(
    OUTPUT  "${ASSET_SRC}"
    COMMAND "${CMAKE_COMMAND}"
            -DINPUT=${ASSET}
            -DOUTPUT=${ASSET_SRC}
            -DNAME=chess_sheet_png
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed.cmake"
    DEPENDS "${ASSET}" "${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed.cmake"
    COMMENT "Embedding chess_sheet.png"
)

# ---- Settings shared by every target ----
function(apply_common_settings tgt)
    target_include_directories(${tgt} PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/third_party")

    if(WIN32)
        target_link_libraries(${tgt} PRIVATE winmm ws2_32)
    endif()

    if(ENABLE_SANITIZERS AND NOT MINGW AND NOT MSVC)
        target_compile_options(${tgt} PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(${tgt} PRIVATE -fsanitize=address,undefined)
    endif()
endfunction()

# ---- Game ----
add_executable(chess
    main.c
    game.c
    engine.c
    uci.c
    net.c
    "${ASSET_SRC}"
)
apply_common_settings(chess)
target_link_libraries(chess PRIVATE raylib)

if(WIN32)
    target_link_libraries(chess PRIVATE gdi32)
endif()

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        # Debug: console attached, symbols kept, no LTO
        target_compile_options(chess PRIVATE -O0 -g)
    else()
        # Release: small
        target_compile_options(chess PRIVATE
            -Os -ffunction-sections -fdata-sections -flto)
        target_link_options(chess PRIVATE -flto)

        if(APPLE)
            target_link_options(chess PRIVATE -Wl,-dead_strip)
        else()
            target_link_options(chess PRIVATE -Wl,--gc-sections -s)
        endif()

        # No console window in release (MinGW only)
        if(MINGW)
            target_link_options(chess PRIVATE -mwindows)
        endif()
    endif()
endif()

# Fully static exe (no MinGW DLLs), Windows/MinGW only, any build type
if(MINGW)
    target_link_options(chess PRIVATE -static)
endif()

# ---- Network test (console app, no raylib) ----
add_executable(nettest net_test.c net.c)
apply_common_settings(nettest)

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(nettest PRIVATE -O0 -g)
endif()
if(MINGW)
    target_link_options(nettest PRIVATE -static)
endif()
