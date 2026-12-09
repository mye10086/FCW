#include "alarm_decision.h"

#include <math.h>

#define ALARM_CRITICAL_TTC_S 2.0f
#define ALARM_CAUTION_TTC_S  4.0f

AlarmLevel alarm_decision_from_ttc(TtcResult ttc)
{
    /* Handle non-closing and invalid TTC states explicitly. */
    switch (ttc.status) {
        case TTC_NO_CLOSING:
            return ALARM_SAFE;

        case TTC_INVALID_INPUT:
            return ALARM_INVALID;

        case TTC_VALID:
            break;

        default:
            return ALARM_INVALID;
    }

    /* Reject malformed values even when the status claims to be valid. */
    if ((!isfinite(ttc.value_s)) || (ttc.value_s < 0.0f)) {
        return ALARM_INVALID;
    }

    /* Apply the project thresholds, including their exact boundaries. */
    if (ttc.value_s <= ALARM_CRITICAL_TTC_S) {
        return ALARM_CRITICAL;
    }

    if (ttc.value_s <= ALARM_CAUTION_TTC_S) {
        return ALARM_CAUTION;
    }

    return ALARM_SAFE;
}