#ifndef FCW_CAMERA_PROTOCOL_H
#define FCW_CAMERA_PROTOCOL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define CAMERA_FRAME_SIZE 4u

typedef enum {
    CAMERA_PARSE_NONE = 0,
    CAMERA_PARSE_VALID,
    CAMERA_PARSE_ERROR
} CameraParseStatus;

typedef struct {
    uint8_t confidence;
    bool lane_lines_present;
} CameraData;

typedef struct {
    uint8_t buffer[CAMERA_FRAME_SIZE];
    size_t count;
} CameraParser;

void camera_parser_init(CameraParser *parser);

CameraParseStatus camera_parser_feed(
    CameraParser *parser,
    uint8_t byte,
    CameraData *data);

#endif