#ifndef FCW_CONFIDENCE_FUSION_H
#define FCW_CONFIDENCE_FUSION_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    float weight;       /* Confidence weight after applying the penalty. */
    bool target_valid;  /* Whether the target can be used by the decision logic. */
} FusionResult;

FusionResult confidence_fusion_evaluate(
    bool radar_valid,
    bool camera_valid,
    uint8_t camera_confidence);

#endif