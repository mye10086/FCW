#include "radar_protocol.h"

#include "crc8.h"

#define RADAR_FRAME_HEADER 0xAAu
#define RADAR_MAX_DISTANCE_MM 250000u

static uint32_t decode_distance_mm(const uint8_t *bytes)
{
    /* Decode an unsigned 32-bit big-endian value. */
    return ((uint32_t)bytes[0] << 24) |
           ((uint32_t)bytes[1] << 16) |
           ((uint32_t)bytes[2] << 8) |
           (uint32_t)bytes[3];
}

static int32_t decode_closing_speed_mmps(const uint8_t *bytes)
{
    const uint16_t raw =
        (uint16_t)(((uint16_t)bytes[0] << 8) | (uint16_t)bytes[1]);

    int32_t speed = (int32_t)raw;

    /* Convert the raw 16-bit two's-complement value to a signed value. */
    if (raw >= 0x8000u) {
        speed -= 65536;
    }

    return speed;
}

static RadarParseStatus validate_and_decode(
    const uint8_t *frame,
    RadarTarget *target)
{
    const uint8_t expected_crc = frame[RADAR_FRAME_SIZE - 1u];
    const uint8_t calculated_crc =
        crc8_calculate(frame, RADAR_FRAME_SIZE - 1u);

    if (calculated_crc != expected_crc) {
        return RADAR_PARSE_ERROR;
    }

    if (frame[1] == 0u) {
        return RADAR_PARSE_ERROR;
    }

    const uint32_t distance_mm = decode_distance_mm(&frame[2]);

    if (distance_mm > RADAR_MAX_DISTANCE_MM) {
        return RADAR_PARSE_ERROR;
    }

    const int32_t closing_speed_mmps =
        decode_closing_speed_mmps(&frame[6]);

    /* Modify the output only after the complete frame has passed validation. */
    target->target_id = frame[1];
    target->distance_m = (float)distance_mm / 1000.0f;
    target->closing_speed_mps = (float)closing_speed_mmps / 1000.0f;

    return RADAR_PARSE_VALID;
}

void radar_parser_init(RadarParser *parser)
{
    parser->count = 0u;
}

RadarParseStatus radar_parser_feed(
    RadarParser *parser,
    uint8_t byte,
    RadarTarget *target)
{
    if (parser->count == 0u) {
        /* Ignore noise while waiting for a frame header. */
        if (byte != RADAR_FRAME_HEADER) {
            return RADAR_PARSE_NONE;
        }

        parser->buffer[0] = byte;
        parser->count = 1u;
        return RADAR_PARSE_NONE;
    }

    parser->buffer[parser->count] = byte;
    ++parser->count;

    if (parser->count < RADAR_FRAME_SIZE) {
        return RADAR_PARSE_NONE;
    }

    /* Reset the byte count before validating the complete frame. */
    parser->count = 0u;

    return validate_and_decode(parser->buffer, target);
}