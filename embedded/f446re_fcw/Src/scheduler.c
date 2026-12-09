#include "scheduler.h"

void fcw_scheduler_init(FcwScheduler *scheduler, uint32_t start_ms)
{
    scheduler->last_run_ms = start_ms;
    scheduler->missed_periods = 0u;
}

bool fcw_scheduler_due(FcwScheduler *scheduler, uint32_t now_ms)
{
    const uint32_t elapsed_ms = now_ms - scheduler->last_run_ms;

    if (elapsed_ms < FCW_SCHEDULER_PERIOD_MS) {
        return false;
    }

    const uint32_t periods_elapsed =
        elapsed_ms / FCW_SCHEDULER_PERIOD_MS;

    /* Record missed slots instead of running a burst of catch-up tasks. */
    if (periods_elapsed > 1u) {
        scheduler->missed_periods += periods_elapsed - 1u;
    }

    scheduler->last_run_ms +=
        periods_elapsed * FCW_SCHEDULER_PERIOD_MS;

    return true;
}