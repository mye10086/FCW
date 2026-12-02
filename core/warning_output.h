#ifndef FCW_WARNING_OUTPUT_H
#define FCW_WARNING_OUTPUT_H

#include <stdbool.h>
#include <stdint.h>

#include "alarm_decision.h"
#include "fcw_fsm.h"

#define WARNING_FAULT_FLASH_INTERVAL_MS 100u

typedef struct {
    bool red_on;
    bool yellow_on;
    bool green_on;
    bool buzzer_on;
} WarningOutput;

WarningOutput warning_output_evaluate(
    FcwSystemState system_state,
    AlarmLevel alarm_level,
    uint32_t now_ms);

#endif