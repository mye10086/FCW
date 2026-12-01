#ifndef FCW_SENSOR_HEALTH_H
#define FCW_SENSOR_HEALTH_H

#include <stdbool.h>
#include <stdint.h>

#define SENSOR_TIMEOUT_MS 200u

typedef enum {
    SENSOR_WAITING = 0,  /* Waiting for the first valid frame. */
    SENSOR_OK,           /* Fresh valid data is available. */
    SENSOR_TIMEOUT       /* Valid data has not arrived in time. */
} SensorHealthStatus;

typedef struct {
    uint32_t last_valid_ms;  /* Time of the last valid frame or startup. */
    bool has_valid_frame;    /* Whether any valid frame has been received. */
} SensorHealth;

void sensor_health_init(SensorHealth *health, uint32_t start_ms);

void sensor_health_on_valid_frame(
    SensorHealth *health,
    uint32_t now_ms);

SensorHealthStatus sensor_health_check(
    const SensorHealth *health,
    uint32_t now_ms);

#endif