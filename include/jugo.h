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
    JUGO_AUDIO_ERROR = -4,
    JUGO_NO_MEMORY = -5
};

typedef struct {
    uint8_t payload[JUGO_PAYLOAD_SIZE];
    float frequency_hz;
    float time_offset_s;
    float snr_db;
} jugo_decode_t;

int jugo_pack(const char *text, uint8_t payload[JUGO_PAYLOAD_SIZE]);
int jugo_unpack(const uint8_t payload[JUGO_PAYLOAD_SIZE], char *text, size_t capacity);
int jugo_decode_wav(const char *path, int mode, jugo_decode_t *results, int capacity);
int jugo_encode_wav(const uint8_t payload[JUGO_PAYLOAD_SIZE], int mode,
                    float frequency_hz, const char *path);

#endif
