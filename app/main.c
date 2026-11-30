#include <stdio.h>

#include "ttc.h"

int main(void)
{
    /* Calculate TTC for a target closing in at 10 m/s from 30 m. */
    TtcResult result = ttc_calculate(30.0f, 10.0f);

    /* Print the value only when the calculation succeeded. */
    if (result.status == TTC_VALID) {
        printf("TTC: %.2f s\n", result.value_s);
    } else {
        puts("TTC is not available");
    }

    return 0;
}