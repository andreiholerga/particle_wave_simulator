cmake_minimum_required(VERSION 3.14)
project(ParticleWaveSimulator C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
set(CMAKE_POLICY_DEFAULT_CMP0135 NEW)

option(ENABLE_COVERAGE "Enable code coverage instrumentation" OFF)

include(FetchContent)
FetchContent_Declare(
    raylib
    URL https://github.com/raysan5/raylib/archive/refs/tags/5.0.tar.gz
)
FetchContent_Declare(
    unity
    URL https://github.com/ThrowTheSwitch/Unity/archive/refs/tags/v2.6.0.tar.gz
)
FetchContent_Declare(
    raygui
    URL https://github.com/raysan5/raygui/archive/refs/tags/4.0.tar.gz
)

set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(raylib unity raygui)

add_library(math_lib STATIC
    src/math/complex.c
    src/math/complex_grid.c
    src/math/pde_solver.c
    src/math/sampler.c
    src/math/vec3.c
    src/math/wave_math.c
)
target_include_directories(math_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_options(math_lib PRIVATE -Wall -Wextra -Wpedantic)
if(NOT WIN32)
    target_link_libraries(math_lib PUBLIC m)
endif()

if(ENABLE_COVERAGE)
    if(CMAKE_C_COMPILER_ID MATCHES "Clang")
        target_compile_options(math_lib PRIVATE -fprofile-instr-generate -fcoverage-mapping -O0 -g -D_FORTIFY_SOURCE=0)
        target_link_options(math_lib PUBLIC -fprofile-instr-generate -fcoverage-mapping)
    elseif(CMAKE_C_COMPILER_ID STREQUAL "GNU")
        target_compile_options(math_lib PRIVATE --coverage -O0 -g)
        target_link_options(math_lib PUBLIC --coverage)
    endif()
endif()

add_library(services_lib STATIC
    src/services/detector_screen.c
    src/services/quantum_sim.c
    src/services/validation.c
)
target_include_directories(services_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_options(services_lib PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(services_lib PUBLIC math_lib)

if(ENABLE_COVERAGE)
    if(CMAKE_C_COMPILER_ID MATCHES "Clang")
        target_compile_options(services_lib PRIVATE -fprofile-instr-generate -fcoverage-mapping -O0 -g -D_FORTIFY_SOURCE=0)
        target_link_options(services_lib PUBLIC -fprofile-instr-generate -fcoverage-mapping)
    elseif(CMAKE_C_COMPILER_ID STREQUAL "GNU")
        target_compile_options(services_lib PRIVATE --coverage -O0 -g)
        target_link_options(services_lib PUBLIC --coverage)
    endif()
endif()

add_library(ui_lib STATIC
    src/ui/camera_controller.c
    src/ui/gui_controls.c
    src/ui/renderer_3d.c
    src/ui/screenshot.c
)
target_include_directories(ui_lib PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${raygui_SOURCE_DIR}/src
)
target_compile_options(ui_lib PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(ui_lib PUBLIC services_lib raylib)

add_executable(sim src/main.c)
target_compile_options(sim PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(sim PRIVATE ui_lib)

enable_testing()

add_executable(test_complex tests/test_complex.c)
target_link_libraries(test_complex PRIVATE math_lib unity)
add_test(NAME complex_tests COMMAND test_complex)

add_executable(test_vec3 tests/test_vec3.c)
target_link_libraries(test_vec3 PRIVATE math_lib unity)
add_test(NAME vec3_tests COMMAND test_vec3)

add_executable(test_complex_grid tests/test_complex_grid.c)
target_link_libraries(test_complex_grid PRIVATE math_lib unity)
add_test(NAME complex_grid_tests COMMAND test_complex_grid)

add_executable(test_wave_math tests/test_wave_math.c)
target_link_libraries(test_wave_math PRIVATE math_lib unity)
add_test(NAME wave_math_tests COMMAND test_wave_math)

add_executable(test_sampler tests/test_sampler.c)
target_link_libraries(test_sampler PRIVATE math_lib unity)
add_test(NAME sampler_tests COMMAND test_sampler)

add_executable(test_pde_solver tests/test_pde_solver.c)
target_link_libraries(test_pde_solver PRIVATE math_lib unity)
add_test(NAME pde_solver_tests COMMAND test_pde_solver)

add_executable(test_validation tests/test_validation.c)
target_link_libraries(test_validation PRIVATE services_lib unity)
add_test(NAME validation_tests COMMAND test_validation)

add_executable(test_detector_screen tests/test_detector_screen.c)
target_link_libraries(test_detector_screen PRIVATE services_lib unity)
add_test(NAME detector_screen_tests COMMAND test_detector_screen)

add_executable(test_quantum_sim tests/test_quantum_sim.c)
target_link_libraries(test_quantum_sim PRIVATE services_lib unity)
add_test(NAME quantum_sim_tests COMMAND test_quantum_sim)

add_executable(test_quantum_integration tests/test_quantum_integration.c)
target_link_libraries(test_quantum_integration PRIVATE services_lib unity)
add_test(NAME quantum_integration_tests COMMAND test_quantum_integration)

add_executable(test_camera_controller tests/test_camera_controller.c)
target_link_libraries(test_camera_controller PRIVATE ui_lib unity)
add_test(NAME camera_controller_tests COMMAND test_camera_controller)

add_executable(test_renderer_3d tests/test_renderer_3d.c)
target_link_libraries(test_renderer_3d PRIVATE ui_lib unity)
add_test(NAME renderer_3d_tests COMMAND test_renderer_3d)

add_executable(test_gui_controls tests/test_gui_controls.c)
target_link_libraries(test_gui_controls PRIVATE ui_lib unity)
add_test(NAME gui_controls_tests COMMAND test_gui_controls)

add_executable(test_screenshot tests/test_screenshot.c)
target_link_libraries(test_screenshot PRIVATE ui_lib unity)
add_test(NAME screenshot_tests COMMAND test_screenshot)
