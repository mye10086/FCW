#include "ttc.h"

#include <math.h>

TtcResult ttc_calculate(float distance_m, float closing_speed_mps)
{
    /* Default to an invalid result until all checks pass. */
    TtcResult result = {TTC_INVALID_INPUT, 0.0f};

    /* Reject non-finite values and negative distances. */
    if ((!isfinite(distance_m)) ||
        (!isfinite(closing_speed_mps)) ||
        (distance_m < 0.0f)) {
        return result;
    }

    /* Zero or negative closing speed means no closing trend. */
    if (closing_speed_mps <= 0.0f) {
        result.status = TTC_NO_CLOSING;
        return result;
    }

    /* Calculate TTC only for a positive closing speed. */
    result.value_s = distance_m / closing_speed_mps;

    /* Reject an overflowed or otherwise non-finite result. */
    if (!isfinite(result.value_s)) {
        result.value_s = 0.0f;
        return result;
    }

    result.status = TTC_VALID;
    return result;
}