#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "crc8.h"
#include "fcw_task.h"
#include "scheduler.h"
#include "warning_output.h"

#define SIMULATION_DURATION_MS 5000u
#define SENSOR_FRAME_PERIOD_MS 50u
#define LOSS_START_MS 1000u
#define LOSS_END_MS 1500u

typedef enum {
    SCENARIO_APPROACHING = 1,
    SCENARIO_RADAR_LOSS,
    SCENARIO_CAMERA_LOSS,
    SCENARIO_CONFIDENCE_CHANGE
} PcScenario;

static const char *scenario_name(PcScenario scenario)
{
    switch (scenario) {
        case SCENARIO_APPROACHING:
            return "Approaching target";
        case SCENARIO_RADAR_LOSS:
            return "Radar loss and recovery";
        case SCENARIO_CAMERA_LOSS:
            return "Camera loss and recovery";
        case SCENARIO_CONFIDENCE_CHANGE:
            return "Confidence change";
        default:
            return "Unknown";
    }
}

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

static const char *health_name(SensorHealthStatus health)
{
    switch (health) {
        case SENSOR_WAITING:
            return "WAITING";
        case SENSOR_OK:
            return "OK";
        case SENSOR_TIMEOUT:
            return "TIMEOUT";
        default:
            return "UNKNOWN";
    }
}

static bool read_scenario(PcScenario *scenario)
{
    unsigned int selection;

    puts("FCW PC simulation");
    puts("");
    puts("1. Approaching target");
    puts("2. Radar loss and recovery");
    puts("3. Camera loss and recovery");
    puts("4. Confidence change");
    puts("");
    printf("Select scenario (1-4): ");

    if (scanf("%u", &selection) != 1) {
        puts("Invalid input: expected a number.");
        return false;
    }

    if ((selection < (unsigned int)SCENARIO_APPROACHING) ||
        (selection > (unsigned int)SCENARIO_CONFIDENCE_CHANGE)) {
        puts("Invalid input: expected a number from 1 to 4.");
        return false;
    }

    *scenario = (PcScenario)selection;
    return true;
}

static bool in_loss_window(uint32_t now_ms)
{
    return (now_ms > LOSS_START_MS) && (now_ms < LOSS_END_MS);
}

static bool radar_transmitting(PcScenario scenario, uint32_t now_ms)
{
    if (scenario != SCENARIO_RADAR_LOSS) {
        return true;
    }

    return !in_loss_window(now_ms);
}

static bool camera_transmitting(PcScenario scenario, uint32_t now_ms)
{
    if (scenario != SCENARIO_CAMERA_LOSS) {
        return true;
    }

    return !in_loss_window(now_ms);
}

static uint8_t scenario_confidence(PcScenario scenario, uint32_t now_ms)
{
    if (scenario != SCENARIO_CONFIDENCE_CHANGE) {
        return 85u;
    }

    if (now_ms < LOSS_START_MS) {
        return 85u;
    }

    if (now_ms < LOSS_END_MS) {
        return 29u;
    }

    return 80u;
}

static void make_radar_frame(uint8_t *frame, uint32_t distance_mm)
{
    const uint16_t closing_speed_mmps = 10000u;

    frame[0] = 0xAAu;
    frame[1] = 0x01u;
    frame[2] = (uint8_t)(distance_mm >> 24);
    frame[3] = (uint8_t)(distance_mm >> 16);
    frame[4] = (uint8_t)(distance_mm >> 8);
    frame[5] = (uint8_t)distance_mm;
    frame[6] = (uint8_t)(closing_speed_mmps >> 8);
    frame[7] = (uint8_t)closing_speed_mmps;
    frame[8] = crc8_calculate(frame, RADAR_FRAME_SIZE - 1u);
}

static void make_camera_frame(uint8_t *frame, uint8_t confidence)
{
    frame[0] = 0xBBu;
    frame[1] = confidence;
    frame[2] = 0x01u;
    frame[3] = crc8_calculate(frame, CAMERA_FRAME_SIZE - 1u);
}

static void send_radar_frame(
    FcwTask *task,
    const uint8_t *frame,
    uint32_t now_ms)
{
    for (size_t index = 0u; index < RADAR_FRAME_SIZE; ++index) {
        (void)fcw_task_on_radar_byte(task, frame[index], now_ms);
    }
}

static void send_camera_frame(
    FcwTask *task,
    const uint8_t *frame,
    uint32_t now_ms)
{
    for (size_t index = 0u; index < CAMERA_FRAME_SIZE; ++index) {
        (void)fcw_task_on_camera_byte(task, frame[index], now_ms);
    }
}

static void print_output(uint32_t now_ms, const FcwTaskOutput *output)
{
    const WarningOutput warning = warning_output_evaluate(
        output->system_state,
        output->alarm_level,
        now_ms);

    printf(
        "%6lu ms | distance=%6.2f m | confidence=%3u | weight=%5.3f |",
        (unsigned long)now_ms,
        output->filtered_distance_m,
        (unsigned)output->camera_data.confidence,
        output->fusion.weight);

    if (output->ttc.status == TTC_VALID) {
        printf(" TTC=%5.2f s |", output->ttc.value_s);
    } else {
        printf(" TTC=   N/A |");
    }

    printf(
        " radar=%-7s | camera=%-7s | %-8s | %s",
        health_name(output->radar_health),
        health_name(output->camera_health),
        alarm_name(output->alarm_level),
        state_name(output->system_state));

    printf(
        " | LED(R=%s,Y=%s,G=%s) | buzzer=%s\n",
        warning.red_on ? "ON" : "OFF",
        warning.yellow_on ? "ON" : "OFF",
        warning.green_on ? "ON" : "OFF",
        warning.buzzer_on ? "ON" : "OFF");
}

int main(void)
{
    PcScenario scenario;
    FcwTask task;
    FcwScheduler scheduler;
    FcwTaskOutput output;

    uint8_t radar_frame[RADAR_FRAME_SIZE];
    uint8_t camera_frame[CAMERA_FRAME_SIZE];

    AlarmLevel previous_alarm = ALARM_INVALID;
    FcwSystemState previous_state = FCW_STARTUP;

    if (!read_scenario(&scenario)) {
        return 1;
    }

    printf("\nRunning scenario: %s\n\n", scenario_name(scenario));

    fcw_task_init(&task, 0u);
    fcw_scheduler_init(&scheduler, 0u);

    for (uint32_t now_ms = 0u;
         now_ms <= SIMULATION_DURATION_MS;
         ++now_ms) {
        /* Produce sensor frames at 20 Hz. */
        if ((now_ms % SENSOR_FRAME_PERIOD_MS) == 0u) {
            /* The target moves even when a sensor stops transmitting. */
            const uint32_t distance_mm = 60000u - (now_ms * 10u);
            const uint8_t confidence =
                scenario_confidence(scenario, now_ms);

            make_radar_frame(radar_frame, distance_mm);
            make_camera_frame(camera_frame, confidence);

            if (radar_transmitting(scenario, now_ms)) {
                send_radar_frame(&task, radar_frame, now_ms);
            }

            if (camera_transmitting(scenario, now_ms)) {
                send_camera_frame(&task, camera_frame, now_ms);
            }
        }

        /* Execute the FCW task at 100 Hz. */
        if (fcw_scheduler_due(&scheduler, now_ms)) {
        output = fcw_task_update(&task, now_ms);

        const bool fault_flash_log =
        (output.system_state == FCW_SENSOR_FAULT) &&
        ((now_ms % WARNING_FAULT_FLASH_INTERVAL_MS) == 0u);

        /* Show the yellow flash every 100 ms during a sensor fault. */
        if (((now_ms % 500u) == 0u) ||
            (output.alarm_level != previous_alarm) ||
            (output.system_state != previous_state) ||
            fault_flash_log) {
            print_output(now_ms, &output);
        }

            previous_alarm = output.alarm_level;
            previous_state = output.system_state;
        }
    }

    return 0;
}