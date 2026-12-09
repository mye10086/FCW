cmake_minimum_required(VERSION 3.16)

project(fcw LANGUAGES C)

add_executable(fcw_demo
    app/main.c
    core/fcw_task.c
    core/scheduler.c
    core/ttc.c
    core/sliding_average.c
    core/alarm_decision.c
    core/confidence_fusion.c
    core/sensor_health.c
    core/fcw_fsm.c
    core/warning_output.c
    protocol/radar_protocol.c
    protocol/camera_protocol.c
    protocol/crc8.c
    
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
    protocol
)

add_executable(fcw_export
    app/export_csv.c
    core/fcw_task.c
    core/scheduler.c
    core/ttc.c
    core/sliding_average.c
    core/alarm_decision.c
    core/confidence_fusion.c
    core/sensor_health.c
    core/fcw_fsm.c
    core/warning_output.c
    protocol/radar_protocol.c
    protocol/camera_protocol.c
    protocol/crc8.c
)

target_compile_features(fcw_export PRIVATE c_std_11)
set_target_properties(fcw_export PROPERTIES C_EXTENSIONS OFF)

target_compile_options(fcw_export PRIVATE
    -Wall
    -Wextra
    -Werror
)

target_include_directories(fcw_export PRIVATE
    core
    protocol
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

add_executable(sliding_average_tests
    tests/unit/test_sliding_average.c
    core/sliding_average.c
)

target_include_directories(sliding_average_tests PRIVATE
    core
)

target_compile_features(sliding_average_tests PRIVATE c_std_11)
set_target_properties(sliding_average_tests PROPERTIES C_EXTENSIONS OFF)

target_compile_options(sliding_average_tests PRIVATE
    -Wall
    -Wextra
    -Werror
)

add_test(NAME sliding_average_tests COMMAND sliding_average_tests)

add_executable(alarm_decision_tests
    tests/unit/test_alarm_decision.c
    core/alarm_decision.c
)

target_include_directories(alarm_decision_tests PRIVATE
    core
)

target_compile_features(alarm_decision_tests PRIVATE c_std_11)
set_target_properties(alarm_decision_tests PROPERTIES C_EXTENSIONS OFF)

target_compile_options(alarm_decision_tests PRIVATE
    -Wall
    -Wextra
    -Werror
)

add_test(NAME alarm_decision_tests COMMAND alarm_decision_tests)

add_executable(confidence_fusion_tests
    tests/unit/test_confidence_fusion.c
    core/confidence_fusion.c
)

target_include_directories(confidence_fusion_tests PRIVATE
    core
)

target_compile_features(confidence_fusion_tests PRIVATE c_std_11)
set_target_properties(confidence_fusion_tests PROPERTIES C_EXTENSIONS OFF)

target_compile_options(confidence_fusion_tests PRIVATE
    -Wall
    -Wextra
    -Werror
)

add_test(NAME confidence_fusion_tests COMMAND confidence_fusion_tests)

add_executable(sensor_health_tests
    tests/unit/test_sensor_health.c
    core/sensor_health.c
)

target_include_directories(sensor_health_tests PRIVATE
    core
)

target_compile_features(sensor_health_tests PRIVATE c_std_11)
set_target_properties(sensor_health_tests PROPERTIES C_EXTENSIONS OFF)

target_compile_options(sensor_health_tests PRIVATE
    -Wall
    -Wextra
    -Werror
)

add_test(NAME sensor_health_tests COMMAND sensor_health_tests)

add_executable(fcw_fsm_tests
    tests/unit/test_fcw_fsm.c
    core/fcw_fsm.c
)

target_include_directories(fcw_fsm_tests PRIVATE
    core
)

target_compile_features(fcw_fsm_tests PRIVATE c_std_11)
set_target_properties(fcw_fsm_tests PROPERTIES C_EXTENSIONS OFF)

target_compile_options(fcw_fsm_tests PRIVATE
    -Wall
    -Wextra
    -Werror
)

add_test(NAME fcw_fsm_tests COMMAND fcw_fsm_tests)

add_executable(test_crc8
    tests/unit/test_crc8.c
    protocol/crc8.c
)

target_include_directories(test_crc8 PRIVATE
    protocol
)

target_compile_features(test_crc8 PRIVATE c_std_11)
set_target_properties(test_crc8 PROPERTIES C_EXTENSIONS OFF)

target_compile_options(test_crc8 PRIVATE
    -Wall
    -Wextra
    -Werror
)

add_test(NAME test_crc8 COMMAND test_crc8)

add_executable(test_radar_protocol
    tests/unit/test_radar_protocol.c
    protocol/radar_protocol.c
    protocol/crc8.c
)

target_include_directories(test_radar_protocol PRIVATE
    protocol
)

target_compile_features(test_radar_protocol PRIVATE c_std_11)
set_target_properties(test_radar_protocol PROPERTIES C_EXTENSIONS OFF)

target_compile_options(test_radar_protocol PRIVATE
    -Wall
    -Wextra
    -Werror
)

add_test(NAME test_radar_protocol COMMAND test_radar_protocol)

add_executable(test_camera_protocol
    tests/unit/test_camera_protocol.c
    protocol/camera_protocol.c
    protocol/crc8.c
)

target_include_directories(test_camera_protocol PRIVATE
    protocol
)

target_compile_features(test_camera_protocol PRIVATE c_std_11)
set_target_properties(test_camera_protocol PROPERTIES C_EXTENSIONS OFF)

target_compile_options(test_camera_protocol PRIVATE
    -Wall
    -Wextra
    -Werror
)

add_test(NAME test_camera_protocol COMMAND test_camera_protocol)

add_executable(fcw_task_tests
    tests/unit/test_fcw_task.c
    core/fcw_task.c
    core/ttc.c
    core/sliding_average.c
    core/alarm_decision.c
    core/confidence_fusion.c
    core/sensor_health.c
    core/fcw_fsm.c
    protocol/radar_protocol.c
    protocol/camera_protocol.c
    protocol/crc8.c
)

target_include_directories(fcw_task_tests PRIVATE
    core
    protocol
)

target_compile_features(fcw_task_tests PRIVATE c_std_11)
set_target_properties(fcw_task_tests PROPERTIES C_EXTENSIONS OFF)

target_compile_options(fcw_task_tests PRIVATE
    -Wall
    -Wextra
    -Werror
)

add_test(NAME fcw_task_tests COMMAND fcw_task_tests)

add_executable(scheduler_tests
    tests/unit/test_scheduler.c
    core/scheduler.c
)

target_include_directories(scheduler_tests PRIVATE
    core
)

target_compile_features(scheduler_tests PRIVATE c_std_11)
set_target_properties(scheduler_tests PROPERTIES C_EXTENSIONS OFF)

target_compile_options(scheduler_tests PRIVATE
    -Wall
    -Wextra
    -Werror
)

add_test(NAME scheduler_tests COMMAND scheduler_tests)

add_executable(warning_output_tests
    tests/unit/test_warning_output.c
    core/warning_output.c
)

target_include_directories(warning_output_tests PRIVATE
    core
)

target_compile_features(warning_output_tests PRIVATE c_std_11)
set_target_properties(warning_output_tests PROPERTIES C_EXTENSIONS OFF)

target_compile_options(warning_output_tests PRIVATE
    -Wall
    -Wextra
    -Werror
)

add_test(NAME warning_output_tests COMMAND warning_output_tests)
