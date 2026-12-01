#include <assert.h>
#include <stddef.h>
#include <stdint.h>

#include "crc8.h"
#include "radar_protocol.h"

static void update_crc(uint8_t *frame)
{
    frame[RADAR_FRAME_SIZE - 1u] =
        crc8_calculate(frame, RADAR_FRAME_SIZE - 1u);
}

static RadarParseStatus feed_frame(
    RadarParser *parser,
    const uint8_t *frame,
    RadarTarget *target)
{
    RadarParseStatus status = RADAR_PARSE_NONE;

    /* Feed one byte at a time, as a UART receiver would. */
    for (size_t index = 0u; index < RADAR_FRAME_SIZE; ++index) {
        status = radar_parser_feed(parser, frame[index], target);

        if (index + 1u < RADAR_FRAME_SIZE) {
            assert(status == RADAR_PARSE_NONE);
        }
    }

    return status;
}

static void test_known_valid_frame(void)
{
    const uint8_t frame[] = {
        0xAAu, 0x01u, 0x00u, 0x00u,
        0x75u, 0x30u, 0x27u, 0x10u, 0x98u
    };
    RadarParser parser;
    RadarTarget target = {0};

    radar_parser_init(&parser);

    assert(feed_frame(&parser, frame, &target) == RADAR_PARSE_VALID);
    assert(target.target_id == 1u);
    assert(target.distance_m == 30.0f);
    assert(target.closing_speed_mps == 10.0f);
}

static void test_noise_before_frame(void)
{
    const uint8_t frame[] = {
        0xAAu, 0x01u, 0x00u, 0x00u,
        0x75u, 0x30u, 0x27u, 0x10u, 0x98u
    };
    RadarParser parser;
    RadarTarget target = {0};

    radar_parser_init(&parser);

    /* Bytes before the frame header must be ignored. */
    assert(radar_parser_feed(&parser, 0x55u, &target) ==
           RADAR_PARSE_NONE);
    assert(radar_parser_feed(&parser, 0x10u, &target) ==
           RADAR_PARSE_NONE);

    assert(feed_frame(&parser, frame, &target) == RADAR_PARSE_VALID);
    assert(target.distance_m == 30.0f);
}

static void test_crc_error_and_recovery(void)
{
    const uint8_t bad_frame[] = {
        0xAAu, 0x01u, 0x00u, 0x00u,
        0x75u, 0x30u, 0x27u, 0x10u, 0x99u
    };
    const uint8_t good_frame[] = {
        0xAAu, 0x01u, 0x00u, 0x00u,
        0x75u, 0x30u, 0x27u, 0x10u, 0x98u
    };
    RadarParser parser;
    RadarTarget target = {7u, 7.0f, 7.0f};

    radar_parser_init(&parser);

    assert(feed_frame(&parser, bad_frame, &target) == RADAR_PARSE_ERROR);

    /* An invalid frame must not overwrite the previous target. */
    assert(target.target_id == 7u);
    assert(target.distance_m == 7.0f);
    assert(target.closing_speed_mps == 7.0f);

    /* The next valid frame must still be accepted. */
    assert(feed_frame(&parser, good_frame, &target) == RADAR_PARSE_VALID);
    assert(target.target_id == 1u);
    assert(target.distance_m == 30.0f);
}

static void test_invalid_target_id(void)
{
    uint8_t frame[] = {
        0xAAu, 0x00u, 0x00u, 0x00u,
        0x75u, 0x30u, 0x27u, 0x10u, 0x00u
    };
    RadarParser parser;
    RadarTarget target = {0};

    update_crc(frame);
    radar_parser_init(&parser);

    assert(feed_frame(&parser, frame, &target) == RADAR_PARSE_ERROR);
}

static void test_distance_limit(void)
{
    uint8_t at_limit[] = {
        0xAAu, 0x01u, 0x00u, 0x03u,
        0xD0u, 0x90u, 0x27u, 0x10u, 0x00u
    };
    uint8_t over_limit[] = {
        0xAAu, 0x01u, 0x00u, 0x03u,
        0xD0u, 0x91u, 0x27u, 0x10u, 0x00u
    };
    RadarParser parser;
    RadarTarget target = {0};

    radar_parser_init(&parser);

    update_crc(at_limit);
    update_crc(over_limit);

    /* 250000 mm is valid, while 250001 mm is rejected. */
    assert(feed_frame(&parser, at_limit, &target) == RADAR_PARSE_VALID);
    assert(target.distance_m == 250.0f);
    assert(feed_frame(&parser, over_limit, &target) == RADAR_PARSE_ERROR);
}

static void test_negative_closing_speed(void)
{
    uint8_t frame[] = {
        0xAAu, 0x01u, 0x00u, 0x00u,
        0x75u, 0x30u, 0xD8u, 0xF0u, 0x00u
    };
    RadarParser parser;
    RadarTarget target = {0};

    update_crc(frame);
    radar_parser_init(&parser);

    assert(feed_frame(&parser, frame, &target) == RADAR_PARSE_VALID);
    assert(target.distance_m == 30.0f);
    assert(target.closing_speed_mps == -10.0f);
}

int main(void)
{
    test_known_valid_frame();
    test_noise_before_frame();
    test_crc_error_and_recovery();
    test_invalid_target_id();
    test_distance_limit();
    test_negative_closing_speed();

    return 0;
}