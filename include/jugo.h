#ifndef JUGO_H
#define JUGO_H

#include <stdint.h>
#include <stddef.h>

enum { JUGO_PAYLOAD_SIZE = 10, JUGO_TEXT_SIZE = 35 };
enum { JUGO_FT8 = 0, JUGO_FT4 = 1 };
enum {
    JUGO_OK = 0,
    JUGO_INVALID = -1,
    JUGO_MESSAGE_ERROR = -2,
    JUGO_NO_SPACE = -3,
    JUGO_AUDIO_ERROR = -4
};

typedef struct {
    uint8_t payload[JUGO_PAYLOAD_SIZE];
    float frequency_hz;
    float time_offset_s;
    float snr_db;
} jugo_decode_t;

enum { JUGO_UNSUPPORTED, JUGO_STANDARD, JUGO_NONSTANDARD, JUGO_FREE_TEXT, JUGO_TELEMETRY };
enum { JUGO_CQ = 1, JUGO_CALL, JUGO_CQ_LETTERS, JUGO_CQ_NUMBER, JUGO_DE, JUGO_QRZ, JUGO_HASH };
enum { JUGO_EMPTY, JUGO_GRID, JUGO_REPORT, JUGO_RRR, JUGO_RR73, JUGO_73 };

typedef struct {
    uint8_t kind;
    union {
        char callsign[14];
        char letters[5];
        uint16_t number;
        struct {
            uint32_t value;
            uint8_t bits;
        } hash;
    };
} jugo_address_t;

typedef struct {
    uint8_t kind;
    uint8_t acknowledged;
    union {
        char grid[5];
        int16_t report;
    };
} jugo_content_t;

typedef struct {
    jugo_address_t to;
    jugo_address_t from;
    jugo_content_t content;
} jugo_structured_t;

typedef struct {
    uint8_t kind;
    uint8_t i3;
    uint8_t n3;
    union {
        jugo_structured_t structured;
        char text[14];
        uint8_t telemetry[9];
        uint8_t payload[JUGO_PAYLOAD_SIZE];
    };
} jugo_message_t;

int jugo_pack(const char *text, uint8_t payload[JUGO_PAYLOAD_SIZE]);
int jugo_unpack(const uint8_t payload[JUGO_PAYLOAD_SIZE], char *text, size_t capacity);
int jugo_unpack_message(const uint8_t payload[JUGO_PAYLOAD_SIZE], jugo_message_t *result);
int jugo_decode_wav(const char *path, int mode, jugo_decode_t *results, int capacity);
int jugo_encode_wav(const uint8_t payload[JUGO_PAYLOAD_SIZE], int mode,
                    float frequency_hz, const char *path);

#endif
