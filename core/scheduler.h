#ifndef FCW_SCHEDULER_H
#define FCW_SCHEDULER_H

#include <stdbool.h>
#include <stdint.h>

#define FCW_SCHEDULER_PERIOD_MS 10u

typedef struct {
    uint32_t last_run_ms;
    uint32_t missed_periods;
} FcwScheduler;

void fcw_scheduler_init(FcwScheduler *scheduler, uint32_t start_ms);

bool fcw_scheduler_due(FcwScheduler *scheduler, uint32_t now_ms);

#endif