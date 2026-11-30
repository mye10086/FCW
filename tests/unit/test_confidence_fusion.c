#include <assert.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>

#include "confidence_fusion.h"

int main(void)
{
    /* Test a high-confidence target. */
    FusionResult result = confidence_fusion_evaluate(true, true, 85u);
    assert(result.target_valid);
    assert(fabsf(result.weight - 0.85f) < 0.0001f);

    /* Test the exact reliable-confidence threshold. */
    result = confidence_fusion_evaluate(true, true, 30u);
    assert(result.target_valid);
    assert(fabsf(result.weight - 0.30f) < 0.0001f);

    /* Test a value immediately below the threshold. */
    result = confidence_fusion_evaluate(true, true, 29u);
    assert(!result.target_valid);
    assert(fabsf(result.weight - 0.145f) < 0.0001f);

    /* Test zero confidence. */
    result = confidence_fusion_evaluate(true, true, 0u);
    assert(!result.target_valid);
    assert(fabsf(result.weight) < 0.0001f);

    /* Test invalid radar data. */
    result = confidence_fusion_evaluate(false, true, 85u);
    assert(!result.target_valid);
    assert(fabsf(result.weight) < 0.0001f);

    /* Test invalid camera data. */
    result = confidence_fusion_evaluate(true, false, 85u);
    assert(!result.target_valid);
    assert(fabsf(result.weight) < 0.0001f);

    /* Test an out-of-range confidence value. */
    result = confidence_fusion_evaluate(true, true, 101u);
    assert(!result.target_valid);
    assert(fabsf(result.weight) < 0.0001f);

    puts("All confidence fusion tests passed");
    return 0;
}