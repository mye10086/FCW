#include "camera_protocol.h"

#include "crc8.h"

#define CAMERA_FRAME_HEADER 0xBBu
#define CAMERA_MAX_CONFIDENCE 100u
#define CAMERA_FLAG_LANE_LINES_PRESENT 0x01u
#define CAMERA_RESERVED_FLAGS_MASK 0xFEu

static CameraParseStatus validate_and_decode(
    const uint8_t *frame,
    CameraData *data)
{
    const uint8_t expected_crc = frame[CAMERA_FRAME_SIZE - 1u];
    const uint8_t calculated_crc =
        crc8_calculate(frame, CAMERA_FRAME_SIZE - 1u);

    if (calculated_crc != expected_crc) {
        return CAMERA_PARSE_ERROR;
    }

    if (frame[1] > CAMERA_MAX_CONFIDENCE) {
        return CAMERA_PARSE_ERROR;
    }

    if ((frame[2] & CAMERA_RESERVED_FLAGS_MASK) != 0u) {
        return CAMERA_PARSE_ERROR;
    }

    /* Modify the output only after all validation checks pass. */
    data->confidence = frame[1];
    data->lane_lines_present =
        (frame[2] & CAMERA_FLAG_LANE_LINES_PRESENT) != 0u;

    return CAMERA_PARSE_VALID;
}

void camera_parser_init(CameraParser *parser)
{
    parser->count = 0u;
}

CameraParseStatus camera_parser_feed(
    CameraParser *parser,
    uint8_t byte,
    CameraData *data)
{
    if (parser->count == 0u) {
        /* Ignore noise while waiting for a frame header. */
        if (byte != CAMERA_FRAME_HEADER) {
            return CAMERA_PARSE_NONE;
        }

        parser->buffer[0] = byte;
        parser->count = 1u;
        return CAMERA_PARSE_NONE;
    }

    parser->buffer[parser->count] = byte;
    ++parser->count;

    if (parser->count < CAMERA_FRAME_SIZE) {
        return CAMERA_PARSE_NONE;
    }

    /* Reset the byte count before validating the complete frame. */
    parser->count = 0u;

    return validate_and_decode(parser->buffer, data);
}