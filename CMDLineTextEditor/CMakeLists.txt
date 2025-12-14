project(CMDLineTextEditor LANGUAGES CXX)

add_executable(CMDLineTextEditor)
target_sources(CMDLineTextEditor PRIVATE
    "src/Application.cpp"
    "src/Command.cpp"
    "src/Components/TextEditor.cpp"
    "src/main.cpp"
    "src/Components/Workspace.cpp"
    "src/TreeDrawer.cpp"
    "src/test.cpp"
    "src/Components/Logging.cpp"
    "src/Components/XMLEditor.cpp"
    "src/Components/XMLNode.cpp"
    "src/Components/Statistics.cpp"
    "src/Components/SpellChecker.cpp"
)

target_include_directories(CMDLineTextEditor PRIVATE
    "src"
    "src/Components"
    "vendors/nlohmann-json/single_include"
    "vendors/hunspell/src"
)

add_subdirectory(vendors/hunspell)
target_compile_definitions(CMDLineTextEditor PRIVATE HUNSPELL_STATIC)
target_link_libraries(CMDLineTextEditor PRIVATE hunspell)

if(WIN32)
    target_link_libraries(CMDLineTextEditor PRIVATE ws2_32)
endif()


if (CMAKE_BUILD_TYPE STREQUAL "")
    set(CMAKE_BUILD_TYPE "Release")
endif ()

if (CMAKE_BUILD_TYPE STREQUAL "Debug")
    target_compile_definitions(CMDLineTextEditor PUBLIC _DEBUG)
elseif (CMAKE_BUILD_TYPE STREQUAL "Release")
    target_compile_definitions(CMDLineTextEditor PUBLIC _RELEASE)
else ()
endif ()

if (MSVC)
    target_compile_options(CMDLineTextEditor PRIVATE /utf-8)
endif()
if (MINGW)
    if (CMAKE_BUILD_TYPE STREQUAL "Release")
        target_link_options(CMDLineTextEditor PRIVATE
                -static-libgcc
                -static-libstdc++
        )
    endif()
endif()

add_custom_command(
        TARGET CMDLineTextEditor POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/testfile
        $<TARGET_FILE_DIR:CMDLineTextEditor>/testfile
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/data
        $<TARGET_FILE_DIR:CMDLineTextEditor>/data
)