#ifndef FCW_FSM_H
#define FCW_FSM_H

#include "sensor_health.h"

typedef enum {
    FCW_STARTUP = 0,     /* Waiting for usable sensor data. */
    FCW_ACTIVE,          /* Normal FCW operation is available. */
    FCW_SENSOR_FAULT     /* At least one sensor has timed out. */
} FcwSystemState;

FcwSystemState fcw_fsm_next_state(
    FcwSystemState current_state,
    SensorHealthStatus radar_health,
    SensorHealthStatus camera_health);

#endif