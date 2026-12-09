#ifndef FCW_SLIDING_AVERAGE_H
#define FCW_SLIDING_AVERAGE_H

#include <stddef.h>

#define SLIDING_AVERAGE_WINDOW_SIZE 5u

typedef struct {
    float samples[SLIDING_AVERAGE_WINDOW_SIZE]; /* Stored recent samples. */
    size_t next_index;                         /* Position of the next write. */
    size_t count;                              /* Number of valid stored samples. */
    float sum;                                 /* Sum of all stored samples. */
} SlidingAverage;

void sliding_average_init(SlidingAverage *filter);

float sliding_average_update(SlidingAverage *filter, float sample);

#endif