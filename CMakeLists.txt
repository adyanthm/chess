cmake_minimum_required(VERSION 3.16)
project(MyGame C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE MinSizeRel)
endif()

find_package(raylib REQUIRED)

# ---- Embed the piece sheet PNG as an object file ----
set(ASSET     "${CMAKE_CURRENT_SOURCE_DIR}/assets/chess_sheet.png")
set(ASSET_OBJ "${CMAKE_CURRENT_BINARY_DIR}/chess_sheet.o")

add_custom_command(
    OUTPUT "${ASSET_OBJ}"
    COMMAND "${CMAKE_LINKER}" -r -b binary
            chess_sheet.png
            -o "${ASSET_OBJ}"
    DEPENDS "${ASSET}"
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets"
)

set_source_files_properties("${ASSET_OBJ}" PROPERTIES
    EXTERNAL_OBJECT TRUE
    GENERATED TRUE
)

# ---- GUI executable (no WIN32 keyword, so we control -mwindows ourselves) ----
add_executable(chess
    renderer.c
    engine.c
    uci.c
    net.c
    "${ASSET_OBJ}"
)

target_include_directories(chess PRIVATE 
    "C:/raylib/w64devkit/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party"
)

target_link_libraries(chess PRIVATE
    "C:/raylib/w64devkit/lib/libraylib.a"
    winmm
    gdi32
    ws2_32
)

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    # Debug: console attached, symbols kept, no LTO -> printf/stderr visible
    target_compile_options(chess PRIVATE -O0 -g)
else()
    # Release: small, no console window
    target_compile_options(chess PRIVATE
        -Os
        -ffunction-sections -fdata-sections
        -fno-asynchronous-unwind-tables -fno-unwind-tables
        -flto
    )
    target_link_options(chess PRIVATE
        -mwindows
        -Wl,--gc-sections
        -flto
        -s                  # strip symbols
        -static             # no MinGW DLLs
    )
endif()

# ---- Network test (console app, no raylib) ----
add_executable(nettest net_test.c net.c)

target_include_directories(nettest PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party"
)

target_compile_options(nettest PRIVATE -O0 -g)
target_link_options(nettest PRIVATE -static)
target_link_libraries(nettest PRIVATE winmm ws2_32)

# In Debug we still want a static exe so it runs anywhere
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    target_link_options(chess PRIVATE -static)
endif()
