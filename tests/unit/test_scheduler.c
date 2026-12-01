#include <assert.h>
#include <stdbool.h>
#include <stdint.h>

#include "scheduler.h"

static void test_normal_periodic_schedule(void)
{
    FcwScheduler scheduler;

    fcw_scheduler_init(&scheduler, 100u);

    assert(!fcw_scheduler_due(&scheduler, 100u));
    assert(!fcw_scheduler_due(&scheduler, 109u));
    assert(fcw_scheduler_due(&scheduler, 110u));

    /* The same period must not trigger twice. */
    assert(!fcw_scheduler_due(&scheduler, 110u));
    assert(!fcw_scheduler_due(&scheduler, 119u));
    assert(fcw_scheduler_due(&scheduler, 120u));
    assert(scheduler.missed_periods == 0u);
}

static void test_late_schedule_and_remaining_time(void)
{
    FcwScheduler scheduler;

    fcw_scheduler_init(&scheduler, 0u);

    /* Two complete periods have elapsed by 25 ms. */
    assert(fcw_scheduler_due(&scheduler, 25u));
    assert(scheduler.last_run_ms == 20u);
    assert(scheduler.missed_periods == 1u);

    /* The remaining 5 ms must be preserved. */
    assert(!fcw_scheduler_due(&scheduler, 29u));
    assert(fcw_scheduler_due(&scheduler, 30u));
    assert(scheduler.missed_periods == 1u);

    /* Running late by several periods records every missed slot. */
    assert(fcw_scheduler_due(&scheduler, 100u));
    assert(scheduler.last_run_ms == 100u);
    assert(scheduler.missed_periods == 7u);
}

static void test_timer_wraparound(void)
{
    FcwScheduler scheduler;

    fcw_scheduler_init(&scheduler, UINT32_MAX - 5u);

    assert(!fcw_scheduler_due(&scheduler, 3u));
    assert(fcw_scheduler_due(&scheduler, 4u));
    assert(scheduler.last_run_ms == 4u);
    assert(scheduler.missed_periods == 0u);
}

int main(void)
{
    test_normal_periodic_schedule();
    test_late_schedule_and_remaining_time();
    test_timer_wraparound();

    return 0;
}