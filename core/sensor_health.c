#include "sensor_health.h"

void sensor_health_init(SensorHealth *health, uint32_t start_ms)
{
    /* Use startup time as the initial timeout reference. */
    health->last_valid_ms = start_ms;
    health->has_valid_frame = false;
}

void sensor_health_on_valid_frame(SensorHealth *health, uint32_t now_ms)
{
    /* Refresh freshness only after the frame has passed validation. */
    health->last_valid_ms = now_ms;
    health->has_valid_frame = true;
}

SensorHealthStatus sensor_health_check(
    const SensorHealth *health,
    uint32_t now_ms)
{
    /* Unsigned subtraction also handles timer wrap-around correctly. */
    uint32_t elapsed_ms = now_ms - health->last_valid_ms;

    /* The requirement uses "over 200 ms", not "200 ms or more". */
    if (elapsed_ms > SENSOR_TIMEOUT_MS) {
        return SENSOR_TIMEOUT;
    }

    if (health->has_valid_frame) {
        return SENSOR_OK;
    }

    return SENSOR_WAITING;
}
