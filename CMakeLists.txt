cmake_minimum_required(VERSION 3.14)
project(ParticleWaveSimulator)

set(CMAKE_C_STANDARD 99)

set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
set(CMAKE_POLICY_DEFAULT_CMP0135 NEW)

include(FetchContent)
FetchContent_Declare(
    raylib
    URL https://github.com/raysan5/raylib/archive/refs/tags/5.0.tar.gz
)

set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(raylib)

add_library(math_lib STATIC src/math/complex.c)
target_include_directories(math_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
if(NOT WIN32)
    target_link_libraries(math_lib PUBLIC m)
endif()

add_executable(sim src/main.c)

target_link_libraries(sim PRIVATE math_lib raylib)