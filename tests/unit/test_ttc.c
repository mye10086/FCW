#include <assert.h>
#include <math.h>
#include <stdio.h>

#include "ttc.h"

int main(void)
{
    /* Test a normal approaching target. */
    TtcResult result = ttc_calculate(30.0f, 10.0f);
    assert(result.status == TTC_VALID);
    assert(fabsf(result.value_s - 3.0f) < 0.0001f);

    /* Test zero closing speed without dividing by zero. */
    result = ttc_calculate(30.0f, 0.0f);
    assert(result.status == TTC_NO_CLOSING);

    /* Test a target moving away. */
    result = ttc_calculate(30.0f, -2.0f);
    assert(result.status == TTC_NO_CLOSING);

    /* Test an invalid negative distance. */
    result = ttc_calculate(-1.0f, 10.0f);
    assert(result.status == TTC_INVALID_INPUT);

    /* Test zero distance with a positive closing speed. */
    result = ttc_calculate(0.0f, 10.0f);
    assert(result.status == TTC_VALID);
    assert(fabsf(result.value_s) < 0.0001f);

    /* Test NaN inputs. */
    result = ttc_calculate(NAN, 10.0f);
    assert(result.status == TTC_INVALID_INPUT);

    result = ttc_calculate(30.0f, NAN);
    assert(result.status == TTC_INVALID_INPUT);

    /* Test infinite inputs. */
    result = ttc_calculate(INFINITY, 10.0f);
    assert(result.status == TTC_INVALID_INPUT);

    result = ttc_calculate(30.0f, INFINITY);
    assert(result.status == TTC_INVALID_INPUT);

    puts("All TTC tests passed");
    return 0;
}