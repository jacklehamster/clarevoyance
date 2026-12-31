# The versions of Clarevoyance: Solstice that one installs (Steam): Windows, and a .app for the Mac.
# Built by .github/workflows/solstice-desktop.yml, with clang everywhere: a machine that computes
# otherwise would not play the same fights (-ffp-contract=off), and MSVC refuses the long
# "else if" chains of the story. The web version and `make solstice` do not use this.
cmake_minimum_required(VERSION 3.20)
project(solstice CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../..)

find_package(SDL2 CONFIG REQUIRED)
find_package(OpenGL REQUIRED)
file(GLOB SOURCES ${ROOT}/src/stage/*.cpp ${ROOT}/src/solstice/*.cpp)
if (WIN32)
    enable_language(RC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")   # nothing else to install
    find_package(GLEW REQUIRED)
    add_executable(solstice WIN32 ${SOURCES} solstice.rc)
    target_link_libraries(solstice PRIVATE GLEW::GLEW)
    target_compile_definitions(solstice PRIVATE _CRT_SECURE_NO_WARNINGS NOMINMAX _USE_MATH_DEFINES
        _ALLOW_COMPILER_AND_STL_VERSION_MISMATCH)   # the clang of GitHub's machine may be older than its library
    # the manifest is ours (accents in the name of a Windows user must not lose the saves)
    target_link_options(solstice PRIVATE /MANIFEST:NO)
else()
    add_executable(solstice ${SOURCES})
    target_compile_definitions(solstice PRIVATE GL_SILENCE_DEPRECATION)
    if (APPLE)
        target_link_libraries(solstice PRIVATE "-framework OpenGL -framework ApplicationServices")
    else()
        find_package(GLEW REQUIRED)
        target_link_libraries(solstice PRIVATE GLEW::GLEW)
    endif()
endif()
target_compile_definitions(solstice PRIVATE SOLSTICE_SHIPPED)
if (MSVC)
    target_compile_options(solstice PRIVATE /clang:-ffp-contract=off /clang:-O2 -Wno-unused-parameter)
else()
    target_compile_options(solstice PRIVATE -O2 -ffp-contract=off)
endif()
target_link_libraries(solstice PRIVATE
    $<TARGET_NAME_IF_EXISTS:SDL2::SDL2main>
    $<IF:$<TARGET_EXISTS:SDL2::SDL2>,SDL2::SDL2,SDL2::SDL2-static>
    OpenGL::GL)
