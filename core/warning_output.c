#include "warning_output.h"

WarningOutput warning_output_evaluate(
    FcwSystemState system_state,
    AlarmLevel alarm_level,
    uint32_t now_ms)
{
    WarningOutput output = {false, false, false, false};

    if (system_state == FCW_SENSOR_FAULT) {
        /* Toggle the yellow LED every 100 ms during a sensor fault. */
        output.yellow_on =
            ((now_ms / WARNING_FAULT_FLASH_INTERVAL_MS) % 2u) == 0u;
        return output;
    }

    if (system_state != FCW_ACTIVE) {
        return output;
    }

    switch (alarm_level) {
        case ALARM_SAFE:
            output.green_on = true;
            break;

        case ALARM_CAUTION:
            output.yellow_on = true;
            break;

        case ALARM_CRITICAL:
            output.red_on = true;
            output.buzzer_on = true;
            break;

        case ALARM_INVALID:
        default:
            /* Keep all outputs off when no valid target is available. */
            break;
    }

    return output;
}