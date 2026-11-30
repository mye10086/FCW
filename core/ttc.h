#ifndef FCW_TTC_H
#define FCW_TTC_H

typedef enum {
    TTC_VALID = 0,          /* A finite TTC value is available. */
    TTC_NO_CLOSING,         /* The target is not closing in. */
    TTC_INVALID_INPUT       /* The input values are not usable. */
} TtcStatus;

typedef struct {
    TtcStatus status;       /* Interpretation of the calculation result. */
    float value_s;          /* Valid only when status is TTC_VALID. */
} TtcResult;

TtcResult ttc_calculate(float distance_m, float closing_speed_mps);

#endif