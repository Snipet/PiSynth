cmake_minimum_required(VERSION 3.16)
project(PiSynth LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

include(FetchContent)

set(HTTPLIB_COMPILE OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    cpp-httplib
    GIT_REPOSITORY https://github.com/yhirose/cpp-httplib.git
    GIT_TAG v0.18.5
)
FetchContent_MakeAvailable(cpp-httplib)

FetchContent_Declare(
    cli11
    GIT_REPOSITORY https://github.com/CLIUtils/CLI11.git
    GIT_TAG v2.4.2
)
FetchContent_MakeAvailable(cli11)

find_package(ALSA REQUIRED)
find_package(Threads REQUIRED)

add_executable(pisynth
    src/main.cpp
    src/audio_engine.cpp
    src/web_server.cpp
)

target_include_directories(pisynth PRIVATE src)
target_link_libraries(pisynth PRIVATE
    httplib::httplib
    CLI11::CLI11
    ALSA::ALSA
    Threads::Threads
)

target_compile_options(pisynth PRIVATE -Wall -Wextra -Wpedantic)
