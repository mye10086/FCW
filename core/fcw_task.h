#ifndef FCW_TASK_H
#define FCW_TASK_H

#include <stdbool.h>
#include <stdint.h>

#include "alarm_decision.h"
#include "camera_protocol.h"
#include "confidence_fusion.h"
#include "fcw_fsm.h"
#include "radar_protocol.h"
#include "sensor_health.h"
#include "sliding_average.h"
#include "ttc.h"

typedef struct {
    RadarTarget radar_target;
    CameraData camera_data;
    float filtered_distance_m;
    TtcResult ttc;
    FusionResult fusion;
    AlarmLevel alarm_level;
    SensorHealthStatus radar_health;
    SensorHealthStatus camera_health;
    FcwSystemState system_state;
} FcwTaskOutput;

typedef struct {
    RadarParser radar_parser;
    CameraParser camera_parser;
    SlidingAverage distance_filter;
    SensorHealth radar_health;
    SensorHealth camera_health;
    FcwSystemState system_state;

    RadarTarget radar_target;
    CameraData camera_data;
    float filtered_distance_m;
    bool has_radar_target;
    bool has_camera_data;

    FcwTaskOutput output;
} FcwTask;

void fcw_task_init(FcwTask *task, uint32_t start_ms);

RadarParseStatus fcw_task_on_radar_byte(
    FcwTask *task,
    uint8_t byte,
    uint32_t now_ms);

CameraParseStatus fcw_task_on_camera_byte(
    FcwTask *task,
    uint8_t byte,
    uint32_t now_ms);

FcwTaskOutput fcw_task_update(FcwTask *task, uint32_t now_ms);

#endif