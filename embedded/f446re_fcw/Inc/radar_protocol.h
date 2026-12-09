#ifndef FCW_RADAR_PROTOCOL_H
#define FCW_RADAR_PROTOCOL_H

#include <stddef.h>
#include <stdint.h>

#define RADAR_FRAME_SIZE 9u

typedef enum {
    RADAR_PARSE_NONE = 0,
    RADAR_PARSE_VALID,
    RADAR_PARSE_ERROR
} RadarParseStatus;

typedef struct {
    uint8_t target_id;
    float distance_m;
    float closing_speed_mps;
} RadarTarget;

typedef struct {
    uint8_t buffer[RADAR_FRAME_SIZE];
    size_t count;
} RadarParser;

void radar_parser_init(RadarParser *parser);

RadarParseStatus radar_parser_feed(
    RadarParser *parser,
    uint8_t byte,
    RadarTarget *target);

#endif