#include <assert.h>
#include <stdbool.h>
#include <stdint.h>

#include "warning_output.h"

static void assert_all_off(WarningOutput output)
{
    assert(!output.red_on);
    assert(!output.yellow_on);
    assert(!output.green_on);
    assert(!output.buzzer_on);
}

static void test_startup_outputs(void)
{
    const WarningOutput output = warning_output_evaluate(
        FCW_STARTUP,
        ALARM_CRITICAL,
        0u);

    /* Startup must suppress normal alarm outputs. */
    assert_all_off(output);
}

static void test_safe_output(void)
{
    const WarningOutput output = warning_output_evaluate(
        FCW_ACTIVE,
        ALARM_SAFE,
        0u);

    assert(!output.red_on);
    assert(!output.yellow_on);
    assert(output.green_on);
    assert(!output.buzzer_on);
}

static void test_caution_output(void)
{
    const WarningOutput output = warning_output_evaluate(
        FCW_ACTIVE,
        ALARM_CAUTION,
        0u);

    assert(!output.red_on);
    assert(output.yellow_on);
    assert(!output.green_on);
    assert(!output.buzzer_on);
}

static void test_critical_output(void)
{
    const WarningOutput output = warning_output_evaluate(
        FCW_ACTIVE,
        ALARM_CRITICAL,
        0u);

    assert(output.red_on);
    assert(!output.yellow_on);
    assert(!output.green_on);
    assert(output.buzzer_on);
}

static void test_invalid_target_output(void)
{
    const WarningOutput output = warning_output_evaluate(
        FCW_ACTIVE,
        ALARM_INVALID,
        0u);

    assert_all_off(output);
}

static void test_sensor_fault_flash(void)
{
    WarningOutput output;

    output = warning_output_evaluate(
        FCW_SENSOR_FAULT,
        ALARM_CRITICAL,
        0u);

    assert(!output.red_on);
    assert(output.yellow_on);
    assert(!output.green_on);
    assert(!output.buzzer_on);

    output = warning_output_evaluate(
        FCW_SENSOR_FAULT,
        ALARM_CRITICAL,
        99u);
    assert(output.yellow_on);

    output = warning_output_evaluate(
        FCW_SENSOR_FAULT,
        ALARM_CRITICAL,
        100u);
    assert(!output.yellow_on);
    assert(!output.buzzer_on);

    output = warning_output_evaluate(
        FCW_SENSOR_FAULT,
        ALARM_CRITICAL,
        199u);
    assert(!output.yellow_on);

    output = warning_output_evaluate(
        FCW_SENSOR_FAULT,
        ALARM_CRITICAL,
        200u);
    assert(output.yellow_on);
    assert(!output.red_on);
    assert(!output.green_on);
    assert(!output.buzzer_on);
}

static void test_invalid_enumerations(void)
{
    const WarningOutput output = warning_output_evaluate(
        (FcwSystemState)99,
        (AlarmLevel)99,
        0u);

    assert_all_off(output);
}

int main(void)
{
    test_startup_outputs();
    test_safe_output();
    test_caution_output();
    test_critical_output();
    test_invalid_target_output();
    test_sensor_fault_flash();
    test_invalid_enumerations();

    return 0;
}