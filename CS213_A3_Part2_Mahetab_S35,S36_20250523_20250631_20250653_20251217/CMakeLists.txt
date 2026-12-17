cmake_minimum_required(VERSION 3.20)

project(TicTacToeProMax LANGUAGES CXX)

# ---------------------------------------------------------------------------
# Global C++ settings
# ---------------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/utf-8)
endif()

set(FRAMEWORK_DIR "${CMAKE_CURRENT_SOURCE_DIR}/Framework")

# ---------------------------------------------------------------------------
# game_core: all game rules / AI / (future) sessions, shared by every entry
# point. This library must NEVER contain main()/WinMain() or ImGui code.
# ---------------------------------------------------------------------------
add_library(game_core STATIC
    "${FRAMEWORK_DIR}/BoardGame_Framework.h"
    "${FRAMEWORK_DIR}/XO_Game.h"
    "${FRAMEWORK_DIR}/XO_Game.cpp"
)

target_include_directories(game_core PUBLIC "${FRAMEWORK_DIR}")

# ---------------------------------------------------------------------------
# Entry point 1: console application (main.cpp)
# ---------------------------------------------------------------------------
add_executable(console_app
    "${FRAMEWORK_DIR}/main.cpp"
)
target_link_libraries(console_app PRIVATE game_core)

# Run from the Framework folder so any data files (dic.txt, ...) resolve.
set_target_properties(console_app PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "${FRAMEWORK_DIR}"
)

# ---------------------------------------------------------------------------
# Entry point 2: native Win32 GUI demo (XO_Windows.cpp, defines WinMain)
# WIN32 -> /SUBSYSTEM:WINDOWS so WinMain is picked up as the entry point.
# ---------------------------------------------------------------------------
add_executable(xo_windows_demo WIN32
    "${FRAMEWORK_DIR}/XO_Windows.cpp"
)
target_link_libraries(xo_windows_demo PRIVATE game_core user32 gdi32)


# ---------------------------------------------------------------------------
# Entry point 3: Part 1/2 Console Suite (all games menu)
# ---------------------------------------------------------------------------
set(PROGRAM_DIR "${CMAKE_CURRENT_SOURCE_DIR}/Programs")
add_executable(board_games_app
    "${PROGRAM_DIR}/BoardGame_Framework.h"
    "${PROGRAM_DIR}/main.cpp"
    "${PROGRAM_DIR}/Ultimate/Ultimate_Game.h"
    "${PROGRAM_DIR}/Ultimate/Ultimate_Game.cpp"
    "${PROGRAM_DIR}/Obstacle/Obstacle_Game.h"
    "${PROGRAM_DIR}/Obstacle/Obstacle_Game.cpp"
    "${PROGRAM_DIR}/Infinity/Infinity_Game.h"
    "${PROGRAM_DIR}/Infinity/Infinity_Game.cpp"
    "${PROGRAM_DIR}/SUS/SUS_Game.h"
    "${PROGRAM_DIR}/SUS/SUS_Game.cpp"
    "${PROGRAM_DIR}/FourInARow/FourInARow_Game.h"
    "${PROGRAM_DIR}/FourInARow/FourInARow_Game.cpp"
    "${PROGRAM_DIR}/Misere/Misere_Game.h"
    "${PROGRAM_DIR}/Misere/Misere_Game.cpp"
    "${PROGRAM_DIR}/Diamond/Diamond_Game.h"
    "${PROGRAM_DIR}/Diamond/Diamond_Game.cpp"
    "${PROGRAM_DIR}/4x4/FourByFour_Game.h"
    "${PROGRAM_DIR}/4x4/FourByFour_Game.cpp"
    "${PROGRAM_DIR}/5x5/FiveByFive_Game.h"
    "${PROGRAM_DIR}/5x5/FiveByFive_Game.cpp"
    "${PROGRAM_DIR}/Pyramid/Pyramid_Game.h"
    "${PROGRAM_DIR}/Pyramid/Pyramid_Game.cpp"
    "${PROGRAM_DIR}/Word/Word_Game.h"
    "${PROGRAM_DIR}/Word/Word_Game.cpp"
)
target_include_directories(board_games_app PRIVATE
    "${PROGRAM_DIR}"
    "${PROGRAM_DIR}/Ultimate"
    "${PROGRAM_DIR}/Obstacle"
    "${PROGRAM_DIR}/Infinity"
    "${PROGRAM_DIR}/SUS"
    "${PROGRAM_DIR}/FourInARow"
    "${PROGRAM_DIR}/Misere"
    "${PROGRAM_DIR}/Diamond"
    "${PROGRAM_DIR}/4x4"
    "${PROGRAM_DIR}/5x5"
    "${PROGRAM_DIR}/Pyramid"
    "${PROGRAM_DIR}/Word"
)
set_target_properties(board_games_app PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "${PROGRAM_DIR}"
)

# ---------------------------------------------------------------------------
# Entry point 4: Part 1 Win32 app (Ultimate + Obstacles)
# ---------------------------------------------------------------------------
add_executable(part1_win32 WIN32
    "${PROGRAM_DIR}/Part1_Win32.cpp"
    "${PROGRAM_DIR}/Ultimate/Ultimate_Game.h"
    "${PROGRAM_DIR}/Ultimate/Ultimate_Game.cpp"
    "${PROGRAM_DIR}/Obstacle/Obstacle_Game.h"
    "${PROGRAM_DIR}/Obstacle/Obstacle_Game.cpp"
)
target_include_directories(part1_win32 PRIVATE
    "${PROGRAM_DIR}"
    "${PROGRAM_DIR}/Ultimate"
    "${PROGRAM_DIR}/Obstacle"
)
target_link_libraries(part1_win32 PRIVATE user32 gdi32)

# ---------------------------------------------------------------------------
# Entry point 5: ImGui GUI (all games) - optional but built when thirdparty exists
# ---------------------------------------------------------------------------
set(THIRDPARTY_DIR "${CMAKE_CURRENT_SOURCE_DIR}/thirdparty(GUI libraries)")
set(GLFW_DIR "${THIRDPARTY_DIR}/glfw-3.4")
set(IMGUI_DIR "${THIRDPARTY_DIR}/imgui")
if (EXISTS "${GLFW_DIR}/CMakeLists.txt" AND EXISTS "${IMGUI_DIR}/imgui.cpp")
    set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
    add_subdirectory("${GLFW_DIR}" "${CMAKE_BINARY_DIR}/_deps/glfw-build" EXCLUDE_FROM_ALL)

    add_library(imgui_lib STATIC
        "${IMGUI_DIR}/imgui.cpp"
        "${IMGUI_DIR}/imgui_draw.cpp"
        "${IMGUI_DIR}/imgui_tables.cpp"
        "${IMGUI_DIR}/imgui_widgets.cpp"
        "${IMGUI_DIR}/imgui_demo.cpp"
        "${IMGUI_DIR}/imgui_impl_glfw.cpp"
        "${IMGUI_DIR}/imgui_impl_opengl3.cpp"
    )
    target_include_directories(imgui_lib PUBLIC "${IMGUI_DIR}")
    target_link_libraries(imgui_lib PUBLIC glfw)
    if (WIN32)
        target_link_libraries(imgui_lib PUBLIC opengl32 gdi32 user32 shell32)
    endif()

    add_executable(gui_app
        "${PROGRAM_DIR}/GUI/ImGuiMain.cpp"
        "${PROGRAM_DIR}/Ultimate/Ultimate_Game.h"
        "${PROGRAM_DIR}/Ultimate/Ultimate_Game.cpp"
        "${PROGRAM_DIR}/Obstacle/Obstacle_Game.h"
        "${PROGRAM_DIR}/Obstacle/Obstacle_Game.cpp"
        "${PROGRAM_DIR}/Infinity/Infinity_Game.h"
        "${PROGRAM_DIR}/Infinity/Infinity_Game.cpp"
        "${PROGRAM_DIR}/SUS/SUS_Game.h"
        "${PROGRAM_DIR}/SUS/SUS_Game.cpp"
        "${PROGRAM_DIR}/FourInARow/FourInARow_Game.h"
        "${PROGRAM_DIR}/FourInARow/FourInARow_Game.cpp"
        "${PROGRAM_DIR}/Misere/Misere_Game.h"
        "${PROGRAM_DIR}/Misere/Misere_Game.cpp"
        "${PROGRAM_DIR}/Diamond/Diamond_Game.h"
        "${PROGRAM_DIR}/Diamond/Diamond_Game.cpp"
        "${PROGRAM_DIR}/4x4/FourByFour_Game.h"
        "${PROGRAM_DIR}/4x4/FourByFour_Game.cpp"
        "${PROGRAM_DIR}/5x5/FiveByFive_Game.h"
        "${PROGRAM_DIR}/5x5/FiveByFive_Game.cpp"
        "${PROGRAM_DIR}/Pyramid/Pyramid_Game.h"
        "${PROGRAM_DIR}/Pyramid/Pyramid_Game.cpp"
        "${PROGRAM_DIR}/Word/Word_Game.h"
        "${PROGRAM_DIR}/Word/Word_Game.cpp"
    )
    target_include_directories(gui_app PRIVATE
        "${PROGRAM_DIR}"
        "${PROGRAM_DIR}/Ultimate"
        "${PROGRAM_DIR}/Obstacle"
        "${PROGRAM_DIR}/Infinity"
        "${PROGRAM_DIR}/SUS"
        "${PROGRAM_DIR}/FourInARow"
        "${PROGRAM_DIR}/Misere"
        "${PROGRAM_DIR}/Diamond"
        "${PROGRAM_DIR}/4x4"
        "${PROGRAM_DIR}/5x5"
        "${PROGRAM_DIR}/Pyramid"
        "${PROGRAM_DIR}/Word"
        "${IMGUI_DIR}"
    )
    target_link_libraries(gui_app PRIVATE imgui_lib glfw)
    if (WIN32)
        target_link_libraries(gui_app PRIVATE opengl32 gdi32 user32 shell32)
    endif()
    set_target_properties(gui_app PROPERTIES
        VS_DEBUGGER_WORKING_DIRECTORY "${PROGRAM_DIR}"
    )
else()
    message(STATUS "ImGui/GLFW thirdparty not found; skipping gui_app target")
endif()

# ---------------------------------------------------------------------------
# Set default Visual Studio startup project to the main console suite
# ---------------------------------------------------------------------------
set_property(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" PROPERTY VS_STARTUP_PROJECT board_games_app)

# ---------------------------------------------------------------------------
# NOTE: XO_Windows.cpp and main.cpp cannot live in the same executable because
# each defines an entry point. They are intentionally separate targets here.
# ---------------------------------------------------------------------------
