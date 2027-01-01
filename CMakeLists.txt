cmake_minimum_required(VERSION 3.20)
project(HillClimbAdventure VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

# ---------------------------------------------------------------------------
# Dependencies (downloaded and built from source with the active MinGW toolchain)
# ---------------------------------------------------------------------------
include(FetchContent)

# FetchContent clones SFML and Box2D with Git. Help it find Git when MSYS2's
# usr/bin (or Git for Windows) is not on PATH, e.g. a MinGW-only PATH.
if(NOT GIT_EXECUTABLE)
    find_program(GIT_EXECUTABLE NAMES git
        HINTS "C:/msys64/mingw64/bin" "C:/msys64/usr/bin" "C:/Program Files/Git/cmd"
    )
endif()

set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_AUDIO ON CACHE BOOL "" FORCE)
set(SFML_BUILD_GRAPHICS ON CACHE BOOL "" FORCE)
set(SFML_BUILD_WINDOW ON CACHE BOOL "" FORCE)
set(SFML_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_DOC OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_TEST_SUITE OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG 2.6.2
    GIT_SHALLOW TRUE
)

set(BOX2D_BUILD_UNIT_TESTS OFF CACHE BOOL "" FORCE)
set(BOX2D_BUILD_TESTBED OFF CACHE BOOL "" FORCE)
set(BOX2D_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(BOX2D_BUILD_SHARED_LIBRARY OFF CACHE BOOL "" FORCE)
set(BOX2D_BUILD_STATIC_LIBRARY ON CACHE BOOL "" FORCE)

FetchContent_Declare(
    box2d
    GIT_REPOSITORY https://github.com/erincatto/box2d.git
    GIT_TAG v2.4.1
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(SFML box2d)

# ---------------------------------------------------------------------------
# Game executable
# ---------------------------------------------------------------------------
set(GAME_SOURCES
    src/main.cpp
    src/Game.cpp
    src/GameManager.cpp
    src/Physics.cpp
    src/Camera.cpp
    src/GraphicsUtil.cpp
    src/Terrain.cpp
    src/Vehicle.cpp
    src/VehicleArt.cpp
    src/Effects.cpp
    src/AudioManager.cpp
    src/Background.cpp
    src/UI.cpp
    src/DSA.cpp
)

add_executable(HillClimbAdventure ${GAME_SOURCES})
target_include_directories(HillClimbAdventure PRIVATE include)
target_link_libraries(HillClimbAdventure PRIVATE sfml-graphics sfml-window sfml-audio sfml-system box2d)
target_compile_options(HillClimbAdventure PRIVATE -Wall -Wextra -Wpedantic)

if(WIN32)
    target_link_options(HillClimbAdventure PRIVATE -static-libgcc -static-libstdc++)
endif()

# Copy runtime assets next to the executable.
add_custom_command(TARGET HillClimbAdventure POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:HillClimbAdventure>/assets"
    COMMENT "Copying game assets beside executable"
)

# Copy OpenAL (needed by SFML Audio when linked statically) and the MinGW
# runtime DLLs beside the executable so the build output is self-contained and
# runs even when C:/msys64/mingw64/bin is not on PATH.
if(WIN32)
    set(OPENAL_DLL "${sfml_SOURCE_DIR}/extlibs/bin/x64/openal32.dll")
    if(EXISTS "${OPENAL_DLL}")
        add_custom_command(TARGET HillClimbAdventure POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${OPENAL_DLL}" "$<TARGET_FILE_DIR:HillClimbAdventure>/openal32.dll"
            COMMENT "Copying openal32.dll"
        )
    endif()

    # MinGW keeps its runtime DLLs next to the compiler. (GCC's
    # -print-file-name only returns a full path for libraries it can resolve,
    # so use the compiler directory first and the query as a fallback.)
    get_filename_component(MINGW_BIN_DIR "${CMAKE_CXX_COMPILER}" DIRECTORY)
    foreach(runtime_dll libgcc_s_seh-1.dll libstdc++-6.dll libwinpthread-1.dll)
        set(RUNTIME_DLL_PATH "")
        if(EXISTS "${MINGW_BIN_DIR}/${runtime_dll}")
            set(RUNTIME_DLL_PATH "${MINGW_BIN_DIR}/${runtime_dll}")
        else()
            execute_process(
                COMMAND "${CMAKE_CXX_COMPILER}" "-print-file-name=${runtime_dll}"
                OUTPUT_VARIABLE QUERIED_DLL
                OUTPUT_STRIP_TRAILING_WHITESPACE
            )
            if(IS_ABSOLUTE "${QUERIED_DLL}" AND EXISTS "${QUERIED_DLL}")
                set(RUNTIME_DLL_PATH "${QUERIED_DLL}")
            endif()
        endif()
        if(RUNTIME_DLL_PATH)
            add_custom_command(TARGET HillClimbAdventure POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${RUNTIME_DLL_PATH}" "$<TARGET_FILE_DIR:HillClimbAdventure>/${runtime_dll}"
                COMMENT "Copying ${runtime_dll}"
            )
        endif()
    endforeach()
endif()
