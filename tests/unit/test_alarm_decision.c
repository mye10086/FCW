#include <assert.h>
#include <math.h>
#include <stdio.h>

#include "alarm_decision.h"

static AlarmLevel decide_valid_ttc(float value_s)
{
    /* Build a valid TTC result for threshold testing. */
    TtcResult input = {TTC_VALID, value_s};
    return alarm_decision_from_ttc(input);
}

int main(void)
{
    /* Test safe, caution, and critical ranges. */
    assert(decide_valid_ttc(5.0f) == ALARM_SAFE);
    assert(decide_valid_ttc(4.0f) == ALARM_CAUTION);
    assert(decide_valid_ttc(3.0f) == ALARM_CAUTION);
    assert(decide_valid_ttc(2.0f) == ALARM_CRITICAL);
    assert(decide_valid_ttc(1.0f) == ALARM_CRITICAL);
    assert(decide_valid_ttc(0.0f) == ALARM_CRITICAL);

    /* Test values immediately outside each threshold. */
    assert(decide_valid_ttc(4.01f) == ALARM_SAFE);
    assert(decide_valid_ttc(2.01f) == ALARM_CAUTION);

    /* Test a target that is not closing in. */
    TtcResult input = {TTC_NO_CLOSING, 0.0f};
    assert(alarm_decision_from_ttc(input) == ALARM_SAFE);

    /* Test invalid input. */
    input.status = TTC_INVALID_INPUT;
    assert(alarm_decision_from_ttc(input) == ALARM_INVALID);

    /* Test malformed values carrying a valid status. */
    input.status = TTC_VALID;
    input.value_s = NAN;
    assert(alarm_decision_from_ttc(input) == ALARM_INVALID);

    input.value_s = -1.0f;
    assert(alarm_decision_from_ttc(input) == ALARM_INVALID);

    puts("All alarm decision tests passed");
    return 0;
}