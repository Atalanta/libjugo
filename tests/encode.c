#include <jugo.h>

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char path[] = "build/test.wav";

static void check_audio(int samples)
{
    FILE *file = fopen(path, "rb");
    assert(file);
    assert(fseek(file, 44, SEEK_SET) == 0);
    int peak = 0;
    for (int i = 0; i < samples; ++i) {
        int lo = fgetc(file);
        int hi = fgetc(file);
        assert(lo != EOF && hi != EOF);
        int value = abs((int16_t)(lo | hi << 8));
        if (i < 6000 || i >= samples - 6000)
            assert(value == 0);
        if (value > peak)
            peak = value;
    }
    assert(peak > 0 && peak <= 8192);
    assert(fgetc(file) == EOF && !ferror(file));
    assert(fclose(file) == 0);
}

static void round_trip(int mode, float frequency, int samples)
{
    uint8_t payload[JUGO_PAYLOAD_SIZE];
    assert(jugo_pack("CQ 2E0IHM IO90", payload) == JUGO_OK);
    assert(jugo_encode_wav(payload, mode, frequency, path) == JUGO_OK);
    check_audio(samples);
    jugo_decode_t results[4];
    assert(jugo_decode_wav(path, mode, results, 4) == 1);
    assert(memcmp(payload, results[0].payload, sizeof payload) == 0);
    assert(fabsf(results[0].frequency_hz - frequency) <= 3);
    assert(remove(path) == 0);
}

static void reject_invalid_requests(void)
{
    uint8_t payload[JUGO_PAYLOAD_SIZE] = {0};
    assert(jugo_encode_wav(payload, 42, 1500, path) == JUGO_INVALID);
    assert(jugo_encode_wav(NULL, JUGO_FT4, 1500, path) == JUGO_INVALID);
    assert(jugo_encode_wav(payload, JUGO_FT4, 1500, NULL) == JUGO_INVALID);
    assert(jugo_encode_wav(payload, JUGO_FT8, NAN, path) == JUGO_INVALID);
    assert(jugo_encode_wav(payload, JUGO_FT8, 1500, "build") == JUGO_AUDIO_ERROR);
}

int main(void)
{
    round_trip(JUGO_FT8, 1500, 168000);
    round_trip(JUGO_FT4, 800, 78000);
    reject_invalid_requests();
}
