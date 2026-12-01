#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "camera_protocol.h"
#include "crc8.h"
#include "fcw_task.h"
#include "radar_protocol.h"

static void assert_float_near(float actual, float expected)
{
    float difference = actual - expected;

    if (difference < 0.0f) {
        difference = -difference;
    }

    assert(difference < 0.0001f);
}

static void make_radar_frame(
    uint8_t *frame,
    uint8_t target_id,
    uint32_t distance_mm,
    int32_t closing_speed_mmps)
{
    uint16_t speed_raw;

    frame[0] = 0xAAu;
    frame[1] = target_id;
    frame[2] = (uint8_t)(distance_mm >> 24);
    frame[3] = (uint8_t)(distance_mm >> 16);
    frame[4] = (uint8_t)(distance_mm >> 8);
    frame[5] = (uint8_t)distance_mm;

    if (closing_speed_mmps < 0) {
        speed_raw = (uint16_t)(65536 + closing_speed_mmps);
    } else {
        speed_raw = (uint16_t)closing_speed_mmps;
    }

    frame[6] = (uint8_t)(speed_raw >> 8);
    frame[7] = (uint8_t)speed_raw;
    frame[8] = crc8_calculate(frame, 8u);
}

static void make_camera_frame(
    uint8_t *frame,
    uint8_t confidence,
    bool lane_lines_present)
{
    frame[0] = 0xBBu;
    frame[1] = confidence;
    frame[2] = lane_lines_present ? 0x01u : 0x00u;
    frame[3] = crc8_calculate(frame, 3u);
}

static RadarParseStatus feed_radar_frame(
    FcwTask *task,
    const uint8_t *frame,
    uint32_t now_ms)
{
    RadarParseStatus status = RADAR_PARSE_NONE;

    for (size_t index = 0u; index < RADAR_FRAME_SIZE; ++index) {
        status = fcw_task_on_radar_byte(task, frame[index], now_ms);
    }

    return status;
}

static CameraParseStatus feed_camera_frame(
    FcwTask *task,
    const uint8_t *frame,
    uint32_t now_ms)
{
    CameraParseStatus status = CAMERA_PARSE_NONE;

    for (size_t index = 0u; index < CAMERA_FRAME_SIZE; ++index) {
        status = fcw_task_on_camera_byte(task, frame[index], now_ms);
    }

    return status;
}

static void test_startup_without_sensor_data(void)
{
    FcwTask task;
    FcwTaskOutput output;

    fcw_task_init(&task, 0u);
    output = fcw_task_update(&task, 0u);

    assert(output.system_state == FCW_STARTUP);
    assert(output.radar_health == SENSOR_WAITING);
    assert(output.camera_health == SENSOR_WAITING);
    assert(output.alarm_level == ALARM_INVALID);
    assert(!output.fusion.target_valid);
}

static void test_valid_sensors_produce_caution(void)
{
    uint8_t radar_frame[RADAR_FRAME_SIZE];
    uint8_t camera_frame[CAMERA_FRAME_SIZE];
    FcwTask task;
    FcwTaskOutput output;

    fcw_task_init(&task, 0u);
    make_radar_frame(radar_frame, 1u, 30000u, 10000);
    make_camera_frame(camera_frame, 85u, true);

    assert(feed_radar_frame(&task, radar_frame, 0u) ==
           RADAR_PARSE_VALID);
    assert(feed_camera_frame(&task, camera_frame, 0u) ==
           CAMERA_PARSE_VALID);

    output = fcw_task_update(&task, 0u);

    assert(output.system_state == FCW_ACTIVE);
    assert(output.radar_health == SENSOR_OK);
    assert(output.camera_health == SENSOR_OK);
    assert(output.fusion.target_valid);
    assert_float_near(output.fusion.weight, 0.85f);
    assert_float_near(output.filtered_distance_m, 30.0f);
    assert(output.ttc.status == TTC_VALID);
    assert_float_near(output.ttc.value_s, 3.0f);
    assert(output.alarm_level == ALARM_CAUTION);
}

static void test_low_confidence_invalidates_target(void)
{
    uint8_t radar_frame[RADAR_FRAME_SIZE];
    uint8_t camera_frame[CAMERA_FRAME_SIZE];
    FcwTask task;
    FcwTaskOutput output;

    fcw_task_init(&task, 0u);
    make_radar_frame(radar_frame, 1u, 30000u, 10000);
    make_camera_frame(camera_frame, 29u, true);

    assert(feed_radar_frame(&task, radar_frame, 0u) ==
           RADAR_PARSE_VALID);
    assert(feed_camera_frame(&task, camera_frame, 0u) ==
           CAMERA_PARSE_VALID);

    output = fcw_task_update(&task, 0u);

    assert(output.system_state == FCW_ACTIVE);
    assert(output.radar_health == SENSOR_OK);
    assert(output.camera_health == SENSOR_OK);
    assert(!output.fusion.target_valid);
    assert_float_near(output.fusion.weight, 0.145f);
    assert(output.ttc.status == TTC_INVALID_INPUT);
    assert(output.alarm_level == ALARM_INVALID);
}

static void test_invalid_radar_frame_does_not_refresh_health(void)
{
    uint8_t radar_frame[RADAR_FRAME_SIZE];
    uint8_t camera_frame[CAMERA_FRAME_SIZE];
    FcwTask task;

    fcw_task_init(&task, 0u);
    make_radar_frame(radar_frame, 1u, 30000u, 10000);
    make_camera_frame(camera_frame, 85u, true);

    assert(feed_radar_frame(&task, radar_frame, 0u) ==
           RADAR_PARSE_VALID);
    assert(feed_camera_frame(&task, camera_frame, 0u) ==
           CAMERA_PARSE_VALID);

    make_radar_frame(radar_frame, 1u, 40000u, 10000);

    /* Corrupt the CRC so the new frame must be rejected. */
    radar_frame[RADAR_FRAME_SIZE - 1u] ^= 0x01u;

    assert(feed_radar_frame(&task, radar_frame, 100u) ==
           RADAR_PARSE_ERROR);

    assert(task.radar_health.last_valid_ms == 0u);
    assert_float_near(task.filtered_distance_m, 30.0f);
}

static void test_radar_timeout_and_recovery(void)
{
    uint8_t radar_frame[RADAR_FRAME_SIZE];
    uint8_t camera_frame[CAMERA_FRAME_SIZE];
    FcwTask task;
    FcwTaskOutput output;

    fcw_task_init(&task, 0u);
    make_radar_frame(radar_frame, 1u, 50000u, 10000);
    make_camera_frame(camera_frame, 85u, true);

    assert(feed_radar_frame(&task, radar_frame, 0u) ==
           RADAR_PARSE_VALID);
    assert(feed_camera_frame(&task, camera_frame, 0u) ==
           CAMERA_PARSE_VALID);
    assert(fcw_task_update(&task, 0u).system_state == FCW_ACTIVE);

    /* Keep only the camera fresh. */
    assert(feed_camera_frame(&task, camera_frame, 150u) ==
           CAMERA_PARSE_VALID);

    output = fcw_task_update(&task, 200u);
    assert(output.system_state == FCW_ACTIVE);

    output = fcw_task_update(&task, 201u);
    assert(output.system_state == FCW_SENSOR_FAULT);
    assert(output.radar_health == SENSOR_TIMEOUT);
    assert(output.camera_health == SENSOR_OK);
    assert(output.alarm_level == ALARM_INVALID);

    /* A new valid radar frame restores normal operation. */
    make_radar_frame(radar_frame, 1u, 30000u, 10000);
    assert(feed_radar_frame(&task, radar_frame, 250u) ==
           RADAR_PARSE_VALID);

    output = fcw_task_update(&task, 250u);
    assert(output.system_state == FCW_ACTIVE);
    assert(output.radar_health == SENSOR_OK);
    assert(output.camera_health == SENSOR_OK);

    /* The filter was reset, so the new average is exactly 30 m. */
    assert_float_near(output.filtered_distance_m, 30.0f);
    assert_float_near(output.ttc.value_s, 3.0f);
    assert(output.alarm_level == ALARM_CAUTION);
}

int main(void)
{
    test_startup_without_sensor_data();
    test_valid_sensors_produce_caution();
    test_low_confidence_invalidates_target();
    test_invalid_radar_frame_does_not_refresh_health();
    test_radar_timeout_and_recovery();

    return 0;
}