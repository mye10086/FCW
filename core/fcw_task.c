#include "fcw_task.h"

static void clear_decision(FcwTaskOutput *output)
{
    output->ttc.status = TTC_INVALID_INPUT;
    output->ttc.value_s = 0.0f;
    output->fusion.weight = 0.0f;
    output->fusion.target_valid = false;
    output->alarm_level = ALARM_INVALID;
}

void fcw_task_init(FcwTask *task, uint32_t start_ms)
{
    /* Zero-initialize all statically allocated task state. */
    *task = (FcwTask){0};

    radar_parser_init(&task->radar_parser);
    camera_parser_init(&task->camera_parser);
    sliding_average_init(&task->distance_filter);

    sensor_health_init(&task->radar_health, start_ms);
    sensor_health_init(&task->camera_health, start_ms);

    task->system_state = FCW_STARTUP;

    task->output.system_state = FCW_STARTUP;
    task->output.radar_health = SENSOR_WAITING;
    task->output.camera_health = SENSOR_WAITING;

    clear_decision(&task->output);
}

RadarParseStatus fcw_task_on_radar_byte(
    FcwTask *task,
    uint8_t byte,
    uint32_t now_ms)
{
    RadarTarget parsed_target = {0};

    const RadarParseStatus status = radar_parser_feed(
        &task->radar_parser,
        byte,
        &parsed_target);

    if (status == RADAR_PARSE_VALID) {
        task->radar_target = parsed_target;
        task->filtered_distance_m = sliding_average_update(
            &task->distance_filter,
            parsed_target.distance_m);
        task->has_radar_target = true;

        sensor_health_on_valid_frame(&task->radar_health, now_ms);
    }

    return status;
}

CameraParseStatus fcw_task_on_camera_byte(
    FcwTask *task,
    uint8_t byte,
    uint32_t now_ms)
{
    CameraData parsed_data = {0};

    const CameraParseStatus status = camera_parser_feed(
        &task->camera_parser,
        byte,
        &parsed_data);

    if (status == CAMERA_PARSE_VALID) {
        task->camera_data = parsed_data;
        task->has_camera_data = true;

        sensor_health_on_valid_frame(&task->camera_health, now_ms);
    }

    return status;
}

FcwTaskOutput fcw_task_update(FcwTask *task, uint32_t now_ms)
{
    const SensorHealthStatus radar_health =
        sensor_health_check(&task->radar_health, now_ms);
    const SensorHealthStatus camera_health =
        sensor_health_check(&task->camera_health, now_ms);

    /* Discard stale radar samples after a radar timeout. */
    if (radar_health == SENSOR_TIMEOUT) {
        sliding_average_init(&task->distance_filter);
        task->radar_target = (RadarTarget){0};
        task->filtered_distance_m = 0.0f;
        task->has_radar_target = false;
    }

    /* Discard stale camera data after a camera timeout. */
    if (camera_health == SENSOR_TIMEOUT) {
        task->camera_data = (CameraData){0};
        task->has_camera_data = false;
    }

    task->system_state = fcw_fsm_next_state(
        task->system_state,
        radar_health,
        camera_health);

    task->output.radar_target = task->radar_target;
    task->output.camera_data = task->camera_data;
    task->output.filtered_distance_m = task->filtered_distance_m;
    task->output.radar_health = radar_health;
    task->output.camera_health = camera_health;
    task->output.system_state = task->system_state;

    if (task->system_state != FCW_ACTIVE) {
        clear_decision(&task->output);
        return task->output;
    }

    task->output.fusion = confidence_fusion_evaluate(
        task->has_radar_target,
        task->has_camera_data,
        task->camera_data.confidence);

    if (!task->output.fusion.target_valid) {
        task->output.ttc.status = TTC_INVALID_INPUT;
        task->output.ttc.value_s = 0.0f;
        task->output.alarm_level = ALARM_INVALID;
        return task->output;
    }

    task->output.ttc = ttc_calculate(
        task->filtered_distance_m,
        task->radar_target.closing_speed_mps);

    task->output.alarm_level =
        alarm_decision_from_ttc(task->output.ttc);

    return task->output;
}