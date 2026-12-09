#include "confidence_fusion.h"

#define CAMERA_CONFIDENCE_MAX             100u
#define CAMERA_CONFIDENCE_RELIABLE_MIN    30u
#define LOW_CONFIDENCE_PENALTY            0.5f
#define CONFIDENCE_SCALE                  100.0f

FusionResult confidence_fusion_evaluate(
    bool radar_valid,
    bool camera_valid,
    uint8_t camera_confidence)
{
    /* Default to an unusable target with zero weight. */
    FusionResult result = {0.0f, false};

    /* Reject invalid sensor data and out-of-range confidence values. */
    if ((!radar_valid) ||
        (!camera_valid) ||
        (camera_confidence > CAMERA_CONFIDENCE_MAX)) {
        return result;
    }

    /* Convert the 0-100 confidence value to a normalized weight. */
    result.weight = (float)camera_confidence / CONFIDENCE_SCALE;

    /* Apply an additional penalty to low-confidence targets. */
    if (camera_confidence < CAMERA_CONFIDENCE_RELIABLE_MIN) {
        result.weight *= LOW_CONFIDENCE_PENALTY;
        return result;
    }

    /* Accept the target only when its confidence is reliable enough. */
    result.target_valid = true;
    return result;
}