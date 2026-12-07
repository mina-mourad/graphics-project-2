# Abandoned Haunted House - DMET 502 Project 2
#
# Build (from this folder, Developer PowerShell or any terminal with CMake):
#   cmake -S . -B build -G "Visual Studio 17 2022" -A x64
#   cmake --build build --config Release
#   build\Release\HauntedHouse.exe
#
# The GLFW and Assimp libraries in lib/ are the prebuilt ones from the Lab 4
# template. They were made with Visual Studio 2022 (v143) for 64-bit Windows,
# so this project only builds with MSVC x64 (not MinGW, not 32-bit).

cmake_minimum_required(VERSION 3.16)
project(HauntedHouse LANGUAGES C CXX)

if(NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR
        "HauntedHouse needs Visual Studio (MSVC) for 64-bit Windows, because lib/glfw3.lib "
        "and lib/assimp-vc143-mt.lib from the Lab 4 template are MSVC x64 libraries.\n"
        "Configure with:  cmake -S . -B build -G \"Visual Studio 17 2022\" -A x64")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(HauntedHouse
    main.cpp
    sound.cpp
    src/glad.c
    # headers (listed so they show up in IDEs)
    shader.h
    shaders.h
    model.h
    mesh.h
    stb_image.h
    sound.h
)

target_include_directories(HauntedHouse PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/include            # glad, KHR, glm
    ${CMAKE_CURRENT_SOURCE_DIR}/External/include   # GLFW, assimp
)

target_link_libraries(HauntedHouse PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/lib/assimp-vc143-mt.lib
    ${CMAKE_CURRENT_SOURCE_DIR}/lib/glfw3.lib
    opengl32
    winmm          # bonus sound effects (sound.cpp)
)

# The program loads "models/..." and "sounds/..." relative to the folder it runs in.
# After every build, copy the Assimp DLL, the models and the sounds next to the .exe,
# so it runs from the build folder (double-click, Visual Studio, CLion, VS Code...).
add_custom_command(TARGET HauntedHouse POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${CMAKE_CURRENT_SOURCE_DIR}/assimp-vc143-mt.dll $<TARGET_FILE_DIR:HauntedHouse>
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/models $<TARGET_FILE_DIR:HauntedHouse>/models
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/sounds $<TARGET_FILE_DIR:HauntedHouse>/sounds
    COMMENT "Copying assimp DLL, models and sounds next to HauntedHouse.exe"
)

# Visual Studio: make HauntedHouse the start-up project and run it from the .exe folder
set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT HauntedHouse)
set_property(TARGET HauntedHouse PROPERTY VS_DEBUGGER_WORKING_DIRECTORY $<TARGET_FILE_DIR:HauntedHouse>)
