#include "sliding_average.h"

void sliding_average_init(SlidingAverage *filter)
{
    /* Reset all state before the filter is used. */
    filter->next_index = 0u;
    filter->count = 0u;
    filter->sum = 0.0f;

    for (size_t i = 0u; i < SLIDING_AVERAGE_WINDOW_SIZE; ++i) {
        filter->samples[i] = 0.0f;
    }
}

float sliding_average_update(SlidingAverage *filter, float sample)
{
    /* Discard the oldest value when the window is already full. */
    if (filter->count == SLIDING_AVERAGE_WINDOW_SIZE) {
        filter->sum -= filter->samples[filter->next_index];
    } else {
        ++filter->count;
    }

    /* Store the new sample and update the running sum. */
    filter->samples[filter->next_index] = sample;
    filter->sum += sample;

    /* Advance and wrap the write index if necessary. */
    ++filter->next_index;
    if (filter->next_index == SLIDING_AVERAGE_WINDOW_SIZE) {
        filter->next_index = 0u;
    }

    return filter->sum / (float)filter->count;
}