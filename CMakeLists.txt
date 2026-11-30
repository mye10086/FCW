cmake_minimum_required(VERSION 3.16)

project(fcw LANGUAGES C)

add_executable(fcw_demo
    app/main.c
)

target_compile_features(fcw_demo PRIVATE c_std_11)
set_target_properties(fcw_demo PROPERTIES C_EXTENSIONS OFF)

target_compile_options(fcw_demo PRIVATE
    -Wall
    -Wextra
    -Werror
)