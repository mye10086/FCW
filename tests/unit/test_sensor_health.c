#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "sensor_health.h"

int main(void)
{
    /* Test startup waiting and the exact timeout boundary. */
    SensorHealth health;
    sensor_health_init(&health, 1000u);

    assert(sensor_health_check(&health, 1100u) == SENSOR_WAITING);
    assert(sensor_health_check(&health, 1200u) == SENSOR_WAITING);
    assert(sensor_health_check(&health, 1201u) == SENSOR_TIMEOUT);

    /* Test fresh data and subsequent timeout. */
    sensor_health_init(&health, 1000u);
    sensor_health_on_valid_frame(&health, 1100u);

    assert(sensor_health_check(&health, 1200u) == SENSOR_OK);
    assert(sensor_health_check(&health, 1300u) == SENSOR_OK);
    assert(sensor_health_check(&health, 1301u) == SENSOR_TIMEOUT);

    /* Test that a newer valid frame refreshes freshness. */
    sensor_health_on_valid_frame(&health, 1400u);
    assert(sensor_health_check(&health, 1600u) == SENSOR_OK);
    assert(sensor_health_check(&health, 1601u) == SENSOR_TIMEOUT);

    /* Test elapsed-time calculation across timer wrap-around. */
    sensor_health_init(&health, UINT32_MAX - 100u);
    sensor_health_on_valid_frame(&health, UINT32_MAX - 50u);

    assert(sensor_health_check(&health, 50u) == SENSOR_OK);
    assert(sensor_health_check(&health, 150u) == SENSOR_TIMEOUT);

    puts("All sensor health tests passed");
    return 0;
}