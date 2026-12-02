#include <stdio.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#include "crc8.h"
#include "fcw_task.h"
#include "scheduler.h"
static const char *alarm_name(AlarmLevel level)
{
    switch (level) {
        case ALARM_SAFE:
            return "SAFE";
        case ALARM_CAUTION:
            return "CAUTION";
        case ALARM_CRITICAL:
            return "CRITICAL";
        case ALARM_INVALID:
            return "INVALID";
        default:
            return "UNKNOWN";
    }
}

static const char *state_name(FcwSystemState state)
{
    switch (state) {
        case FCW_STARTUP:
            return "STARTUP";
        case FCW_ACTIVE:
            return "ACTIVE";
        case FCW_SENSOR_FAULT:
            return "SENSOR_FAULT";
        default:
            return "UNKNOWN";
    }
}

static void print_output(uint32_t now_ms, const FcwTaskOutput *output)
{
    printf(
        "%6lu ms | distance=%6.2f m | confidence=%3u | "
        "TTC=%5.2f s | %-8s | %s\n",
        (unsigned long)now_ms,
        output->filtered_distance_m,
        (unsigned)output->camera_data.confidence,
        output->ttc.value_s,
        alarm_name(output->alarm_level),
        state_name(output->system_state));
}

int main(void)
{
    FcwTask task;
    FcwScheduler scheduler;
    FcwTaskOutput output;

    uint8_t radar_frame[RADAR_FRAME_SIZE] = {
        0xAAu, 0x01u, 0x00u, 0x00u,
        0x00u, 0x00u, 0x27u, 0x10u, 0x00u
    };

    uint8_t camera_frame[CAMERA_FRAME_SIZE] = {
        0xBBu, 85u, 0x01u, 0x00u
    };

    AlarmLevel previous_alarm = ALARM_INVALID;
    FcwSystemState previous_state = FCW_STARTUP;

    fcw_task_init(&task, 0u);
    fcw_scheduler_init(&scheduler, 0u);

    camera_frame[CAMERA_FRAME_SIZE - 1u] =
        crc8_calculate(camera_frame, CAMERA_FRAME_SIZE - 1u);

    puts("PC radar-loss and recovery simulation");

    for (uint32_t now_ms = 0u; now_ms <= 5000u; ++now_ms) {
        /* Feed a new pair of sensor frames every 50 ms. */
        if ((now_ms % 50u) == 0u) {
            const uint32_t distance_mm = 60000u - (now_ms * 10u);

            radar_frame[2] = (uint8_t)(distance_mm >> 24);
            radar_frame[3] = (uint8_t)(distance_mm >> 16);
            radar_frame[4] = (uint8_t)(distance_mm >> 8);
            radar_frame[5] = (uint8_t)distance_mm;
            radar_frame[RADAR_FRAME_SIZE - 1u] =
                crc8_calculate(radar_frame, RADAR_FRAME_SIZE - 1u);

    const bool radar_transmitting =
        (now_ms <= 1000u) || (now_ms >= 1500u);

    /* Stop radar transmission between 1000 ms and 1500 ms. */
    if (radar_transmitting) {
        for (size_t index = 0u; index < RADAR_FRAME_SIZE; ++index) {
         (void)fcw_task_on_radar_byte(
            &task,
            radar_frame[index],
            now_ms);
    }
}

            for (size_t index = 0u; index < CAMERA_FRAME_SIZE; ++index) {
                (void)fcw_task_on_camera_byte(
                    &task,
                    camera_frame[index],
                    now_ms);
            }
        }

        /* Run the FCW task every 10 ms. */
        if (fcw_scheduler_due(&scheduler, now_ms)) {
            output = fcw_task_update(&task, now_ms);

            if (((now_ms % 500u) == 0u) ||
                (output.alarm_level != previous_alarm) ||
                (output.system_state != previous_state)) {
                print_output(now_ms, &output);
            }

            previous_alarm = output.alarm_level;
            previous_state = output.system_state;
        }
    }

    return 0;
}
