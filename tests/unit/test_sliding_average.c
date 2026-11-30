#include <assert.h>
#include <math.h>
#include <stdio.h>

#include "sliding_average.h"

int main(void)
{
    SlidingAverage filter;
    sliding_average_init(&filter);

    /* Test the startup phase before the window is full. */
    assert(fabsf(sliding_average_update(&filter, 10.0f) - 10.0f) < 0.0001f);
    assert(fabsf(sliding_average_update(&filter, 20.0f) - 15.0f) < 0.0001f);
    assert(fabsf(sliding_average_update(&filter, 30.0f) - 20.0f) < 0.0001f);
    assert(fabsf(sliding_average_update(&filter, 40.0f) - 25.0f) < 0.0001f);

    /* Test the first complete five-sample window. */
    assert(fabsf(sliding_average_update(&filter, 50.0f) - 30.0f) < 0.0001f);

    /* Test replacement of the oldest sample. */
    assert(fabsf(sliding_average_update(&filter, 60.0f) - 40.0f) < 0.0001f);
    assert(filter.count == SLIDING_AVERAGE_WINDOW_SIZE);

    /* Test that reinitialization clears the previous history. */
    sliding_average_init(&filter);
    assert(filter.count == 0u);
    assert(fabsf(sliding_average_update(&filter, 100.0f) - 100.0f) < 0.0001f);

    puts("All sliding average tests passed");
    return 0;
}