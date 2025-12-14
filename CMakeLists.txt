cmake_minimum_required (VERSION 3.20)
project (DesignPatternTextEditorLab LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(ARCH x64)

if (WIN32)
    add_compile_definitions(PLATFORM_WINDOWS)
elseif (APPLE)
    add_compile_definitions(PLATFORM_APPLE)
elseif (UNIX)
    add_compile_definitions(PLATFORM_UNIX)
else ()
endif ()

add_subdirectory("CMDLineTextEditor")