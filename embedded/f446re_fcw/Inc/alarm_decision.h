#ifndef FCW_ALARM_DECISION_H
#define FCW_ALARM_DECISION_H

#include "ttc.h"

typedef enum {
    ALARM_SAFE = 0,      /* No warning is required. */
    ALARM_CAUTION,       /* The driver should pay attention. */
    ALARM_CRITICAL,      /* Immediate collision warning. */
    ALARM_INVALID        /* No valid decision can be made. */
} AlarmLevel;

AlarmLevel alarm_decision_from_ttc(TtcResult ttc);

#endif