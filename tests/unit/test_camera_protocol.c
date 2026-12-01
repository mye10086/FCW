#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "camera_protocol.h"
#include "crc8.h"

static void update_crc(uint8_t *frame)
{
    frame[CAMERA_FRAME_SIZE - 1u] =
        crc8_calculate(frame, CAMERA_FRAME_SIZE - 1u);
}

static CameraParseStatus feed_frame(
    CameraParser *parser,
    const uint8_t *frame,
    CameraData *data)
{
    CameraParseStatus status = CAMERA_PARSE_NONE;

    /* Feed one byte at a time, as an I2C receiver would. */
    for (size_t index = 0u; index < CAMERA_FRAME_SIZE; ++index) {
        status = camera_parser_feed(parser, frame[index], data);

        if (index + 1u < CAMERA_FRAME_SIZE) {
            assert(status == CAMERA_PARSE_NONE);
        }
    }

    return status;
}

static void test_valid_frame_with_lane_lines(void)
{
    uint8_t frame[] = {0xBBu, 0x55u, 0x01u, 0x00u};
    CameraParser parser;
    CameraData data = {0};

    update_crc(frame);
    camera_parser_init(&parser);

    assert(feed_frame(&parser, frame, &data) == CAMERA_PARSE_VALID);
    assert(data.confidence == 85u);
    assert(data.lane_lines_present);
}

static void test_confidence_boundaries_and_no_lane_lines(void)
{
    uint8_t zero_confidence[] = {0xBBu, 0u, 0x00u, 0x00u};
    uint8_t full_confidence[] = {0xBBu, 100u, 0x01u, 0x00u};
    CameraParser parser;
    CameraData data = {0};

    camera_parser_init(&parser);
    update_crc(zero_confidence);
    update_crc(full_confidence);

    assert(feed_frame(&parser, zero_confidence, &data) ==
           CAMERA_PARSE_VALID);
    assert(data.confidence == 0u);
    assert(!data.lane_lines_present);

    /* A second valid frame must work without reinitializing the parser. */
    assert(feed_frame(&parser, full_confidence, &data) ==
           CAMERA_PARSE_VALID);
    assert(data.confidence == 100u);
    assert(data.lane_lines_present);
}

static void test_noise_before_frame(void)
{
    uint8_t frame[] = {0xBBu, 0x55u, 0x01u, 0x00u};
    CameraParser parser;
    CameraData data = {0};

    camera_parser_init(&parser);
    update_crc(frame);

    /* Bytes before the frame header must be ignored. */
    assert(camera_parser_feed(&parser, 0xAAu, &data) ==
           CAMERA_PARSE_NONE);
    assert(camera_parser_feed(&parser, 0x10u, &data) ==
           CAMERA_PARSE_NONE);

    assert(feed_frame(&parser, frame, &data) == CAMERA_PARSE_VALID);
    assert(data.confidence == 85u);
}

static void test_crc_error_and_recovery(void)
{
    uint8_t frame[] = {0xBBu, 0x55u, 0x01u, 0x00u};
    CameraParser parser;
    CameraData data = {7u, true};

    camera_parser_init(&parser);
    update_crc(frame);

    /* Corrupt only the transmitted CRC byte. */
    frame[CAMERA_FRAME_SIZE - 1u] ^= 0x01u;

    assert(feed_frame(&parser, frame, &data) == CAMERA_PARSE_ERROR);

    /* An invalid frame must not overwrite the previous output. */
    assert(data.confidence == 7u);
    assert(data.lane_lines_present);

    update_crc(frame);

    /* The next valid frame must still be accepted. */
    assert(feed_frame(&parser, frame, &data) == CAMERA_PARSE_VALID);
    assert(data.confidence == 85u);
}

static void test_invalid_confidence(void)
{
    uint8_t frame[] = {0xBBu, 101u, 0x01u, 0x00u};
    CameraParser parser;
    CameraData data = {0};

    camera_parser_init(&parser);
    update_crc(frame);

    assert(feed_frame(&parser, frame, &data) == CAMERA_PARSE_ERROR);
}

static void test_reserved_flag_bits(void)
{
    uint8_t frame[] = {0xBBu, 0x55u, 0x02u, 0x00u};
    CameraParser parser;
    CameraData data = {0};

    camera_parser_init(&parser);
    update_crc(frame);

    assert(feed_frame(&parser, frame, &data) == CAMERA_PARSE_ERROR);
}

int main(void)
{
    test_valid_frame_with_lane_lines();
    test_confidence_boundaries_and_no_lane_lines();
    test_noise_before_frame();
    test_crc_error_and_recovery();
    test_invalid_confidence();
    test_reserved_flag_bits();

    return 0;
}