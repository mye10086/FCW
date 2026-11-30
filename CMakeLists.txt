cmake_minimum_required(VERSION 3.16)

project(fcw LANGUAGES C)

add_executable(fcw_demo
    app/main.c
    core/ttc.c
)

target_compile_features(fcw_demo PRIVATE c_std_11)
set_target_properties(fcw_demo PROPERTIES C_EXTENSIONS OFF)

target_compile_options(fcw_demo PRIVATE
    -Wall
    -Wextra
    -Werror
)
target_include_directories(fcw_demo PRIVATE
    core
)

enable_testing()

add_executable(ttc_tests
    tests/unit/test_ttc.c
    core/ttc.c
)

target_include_directories(ttc_tests PRIVATE
    core
)

target_compile_features(ttc_tests PRIVATE c_std_11)
set_target_properties(ttc_tests PROPERTIES C_EXTENSIONS OFF)

target_compile_options(ttc_tests PRIVATE
    -Wall
    -Wextra
    -Werror
)

add_test(NAME ttc_tests COMMAND ttc_tests)