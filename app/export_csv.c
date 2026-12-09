#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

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

static bool write_csv_row(
    FILE *file,
    uint32_t now_ms,
    const FcwTaskOutput *output)
{
    const WarningOutput warning = warning_output_evaluate(
        output->system_state,
        output->alarm_level,
        now_ms);

    if (fprintf(
            file,
            "%lu,%.6f,",
            (unsigned long)now_ms,
            output->filtered_distance_m) < 0) {
        return false;
    }

    /* Leave invalid TTC empty instead of exporting a misleading number. */
    if (output->ttc.status == TTC_VALID) {
        if (fprintf(file, "%.6f,", output->ttc.value_s) < 0) {
            return false;
        }
    } else if (fputs(",", file) == EOF) {
        return false;
    }

    return fprintf(
               file,
               "%u,%.6f,%s,%s,%s,%s,%u,%u,%u,%u\n",
               (unsigned)output->camera_data.confidence,
               output->fusion.weight,
               health_name(output->radar_health),
               health_name(output->camera_health),
               alarm_name(output->alarm_level),
               state_name(output->system_state),
               warning.red_on ? 1u : 0u,
               warning.yellow_on ? 1u : 0u,
               warning.green_on ? 1u : 0u,
               warning.buzzer_on ? 1u : 0u) >= 0;
}

int main(int argc, char **argv)
{
    FcwTask task;
    FcwScheduler scheduler;
    FcwTaskOutput output;
    FILE *csv_file;
    PcScenario scenario;
    char *end = NULL;
    unsigned long selection;

    uint8_t radar_frame[RADAR_FRAME_SIZE];
    uint8_t camera_frame[CAMERA_FRAME_SIZE];

    if (argc != 3) {
        fprintf(
            stderr,
            "Usage: %s <scenario 1-4> <output.csv>\n",
            argv[0]);
        return 2;
    }

    selection = strtoul(argv[1], &end, 10);

    if ((end == argv[1]) ||
        (*end != '\0') ||
        (selection < (unsigned long)SCENARIO_APPROACHING) ||
        (selection > (unsigned long)SCENARIO_CONFIDENCE_CHANGE)) {
        fputs("Invalid scenario: expected a number from 1 to 4.\n", stderr);
        return 2;
    }

    scenario = (PcScenario)selection;
    csv_file = fopen(argv[2], "w");

    if (csv_file == NULL) {
        fprintf(stderr, "Cannot open output file: %s\n", argv[2]);
        return 1;
    }

    if (fputs(
            "time_ms,filtered_distance_m,ttc_s,camera_confidence,"
            "camera_weight,radar_health,camera_health,alarm_level,"
            "system_state,red_on,yellow_on,green_on,buzzer_on\n",
            csv_file) == EOF) {
        fputs("Failed to write CSV header.\n", stderr);
        (void)fclose(csv_file);
        return 1;
    }

    fcw_task_init(&task, 0u);
    fcw_scheduler_init(&scheduler, 0u);

    for (uint32_t now_ms = 0u;
         now_ms <= SIMULATION_DURATION_MS;
         ++now_ms) {
        /* Produce sensor frames at 20 Hz. */
        if ((now_ms % SENSOR_FRAME_PERIOD_MS) == 0u) {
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

        /* Export every FCW update at 100 Hz. */
        if (fcw_scheduler_due(&scheduler, now_ms)) {
            output = fcw_task_update(&task, now_ms);

            if (!write_csv_row(csv_file, now_ms, &output)) {
                fputs("Failed while writing CSV data.\n", stderr);
                (void)fclose(csv_file);
                return 1;
            }
        }
    }

    if (fclose(csv_file) != 0) {
        fputs("Failed to close CSV file cleanly.\n", stderr);
        return 1;
    }

    printf("CSV exported: %s\n", argv[2]);
    return 0;
}