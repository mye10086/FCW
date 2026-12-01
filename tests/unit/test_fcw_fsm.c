#include <assert.h>
#include <stdio.h>

#include "fcw_fsm.h"

int main(void)
{
    /* Test startup while both sensors are still waiting. */
    FcwSystemState state = fcw_fsm_next_state(
        FCW_STARTUP, SENSOR_WAITING, SENSOR_WAITING);
    assert(state == FCW_STARTUP);

    /* Test startup with only one healthy sensor. */
    state = fcw_fsm_next_state(
        FCW_STARTUP, SENSOR_OK, SENSOR_WAITING);
    assert(state == FCW_STARTUP);

    /* Test activation when both sensors become healthy. */
    state = fcw_fsm_next_state(
        FCW_STARTUP, SENSOR_OK, SENSOR_OK);
    assert(state == FCW_ACTIVE);

    /* Test continued normal operation. */
    state = fcw_fsm_next_state(
        FCW_ACTIVE, SENSOR_OK, SENSOR_OK);
    assert(state == FCW_ACTIVE);

    /* Test radar timeout during normal operation. */
    state = fcw_fsm_next_state(
        FCW_ACTIVE, SENSOR_TIMEOUT, SENSOR_OK);
    assert(state == FCW_SENSOR_FAULT);

    /* Test camera timeout during normal operation. */
    state = fcw_fsm_next_state(
        FCW_ACTIVE, SENSOR_OK, SENSOR_TIMEOUT);
    assert(state == FCW_SENSOR_FAULT);

    /* Test that incomplete recovery keeps the fault state. */
    state = fcw_fsm_next_state(
        FCW_SENSOR_FAULT, SENSOR_OK, SENSOR_WAITING);
    assert(state == FCW_SENSOR_FAULT);

    /* Test recovery after both sensors become healthy. */
    state = fcw_fsm_next_state(
        FCW_SENSOR_FAULT, SENSOR_OK, SENSOR_OK);
    assert(state == FCW_ACTIVE);

    /* Test a malformed health status. */
    state = fcw_fsm_next_state(
        FCW_ACTIVE, (SensorHealthStatus)99, SENSOR_OK);
    assert(state == FCW_SENSOR_FAULT);

    puts("All FCW FSM tests passed");
    return 0;
}