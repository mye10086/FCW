#include "fcw_fsm.h"

#include <stdbool.h>

static bool health_status_is_valid(SensorHealthStatus status)
{
    /* Check for values outside the defined health-status enum. */
    return (status == SENSOR_WAITING) ||
           (status == SENSOR_OK) ||
           (status == SENSOR_TIMEOUT);
}

FcwSystemState fcw_fsm_next_state(
    FcwSystemState current_state,
    SensorHealthStatus radar_health,
    SensorHealthStatus camera_health)
{
    /* Treat malformed health states as a sensor fault. */
    if ((!health_status_is_valid(radar_health)) ||
        (!health_status_is_valid(camera_health))) {
        return FCW_SENSOR_FAULT;
    }

    /* A timeout on either sensor always has the highest priority. */
    if ((radar_health == SENSOR_TIMEOUT) ||
        (camera_health == SENSOR_TIMEOUT)) {
        return FCW_SENSOR_FAULT;
    }

    /* Normal operation requires both sensors to be healthy. */
    if ((radar_health == SENSOR_OK) &&
        (camera_health == SENSOR_OK)) {
        return FCW_ACTIVE;
    }

    /* Do not leave fault state until both sensors have recovered. */
    if (current_state == FCW_SENSOR_FAULT) {
        return FCW_SENSOR_FAULT;
    }

    /* Otherwise, the system is still waiting for usable data. */
    return FCW_STARTUP;
}