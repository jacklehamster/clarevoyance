# CMakeLists.txt — the Windows build (MSVC + vcpkg: SDL2, GLEW).
# macOS / Linux / web use the Makefile; this exists for the Windows release
# (.github/workflows/windows.yml).
cmake_minimum_required(VERSION 3.20)
project(clarevoyance CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SDL2 CONFIG REQUIRED)
find_package(GLEW REQUIRED)
find_package(OpenGL REQUIRED)

file(GLOB CV_SOURCES src/engine/*.cpp src/game/*.cpp)
add_executable(clarevoyance WIN32 ${CV_SOURCES})
set_target_properties(clarevoyance PROPERTIES OUTPUT_NAME clarevoyance-game)
target_include_directories(clarevoyance PRIVATE src/engine src/game)
target_link_libraries(clarevoyance PRIVATE
    $<TARGET_NAME_IF_EXISTS:SDL2::SDL2main>
    $<IF:$<TARGET_EXISTS:SDL2::SDL2>,SDL2::SDL2,SDL2::SDL2-static>
    GLEW::GLEW OpenGL::GL)
if (MSVC)
    # /fp:precise does not contract a*b+c into FMA: the same floats as the other builds.
    target_compile_options(clarevoyance PRIVATE /fp:precise /utf-8 /W3 /bigobj)
    target_compile_definitions(clarevoyance PRIVATE _CRT_SECURE_NO_WARNINGS NOMINMAX _USE_MATH_DEFINES)
endif()
