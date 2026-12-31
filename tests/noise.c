#include <jugo.h>

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

enum { SAMPLES = 168000, START = 6000, ACTIVE = 151680 };

static double uniform(uint32_t *seed)
{
    *seed = 1664525u * *seed + 1013904223u;
    return (*seed + 0.5) / 4294967296.0;
}

static double gaussian(uint32_t *seed)
{
    double radius = sqrt(-2 * log(uniform(seed)));
    return radius * cos(6.283185307179586 * uniform(seed));
}

static void write_noisy_cq(double snr)
{
    FILE *input = fopen("build/clean.wav", "rb");
    assert(input);
    uint8_t header[44];
    assert(fread(header, 1, sizeof header, input) == sizeof header);
    static double samples[SAMPLES];
    double energy = 0;
    for (int i = 0; i < SAMPLES; ++i) {
        int lo = fgetc(input);
        int hi = fgetc(input);
        assert(lo != EOF && hi != EOF);
        samples[i] = (int16_t)(lo | hi << 8) / 32768.0;
        if (i >= START && i < START + ACTIVE)
            energy += samples[i] * samples[i];
    }
    assert(fclose(input) == 0);

    const double sigma = 0.1;
    double power = sigma * sigma * (2500.0 / 6000) * pow(10, snr / 10);
    double gain = sqrt(power / (energy / ACTIVE));
    FILE *output = fopen("build/noisy.wav", "wb");
    assert(output);
    assert(fwrite(header, 1, sizeof header, output) == sizeof header);
    uint32_t seed = 1;
    for (int i = 0; i < SAMPLES; ++i) {
        double sample = samples[i] * gain + sigma * gaussian(&seed);
        uint16_t value = (int16_t)lround(32767 * fmin(1, fmax(-1, sample)));
        fputc(value & 255, output);
        fputc(value >> 8, output);
    }
    assert(fclose(output) == 0);
}

int main(void)
{
    uint8_t payload[JUGO_PAYLOAD_SIZE];
    assert(jugo_pack("CQ 2E0IHM IO90", payload) == JUGO_OK);
    assert(jugo_encode_wav(payload, JUGO_FT8, 1503.7f, "build/clean.wav") == JUGO_OK);
    const int levels[] = {-18, -10, 0, 10};
    for (size_t i = 0; i < sizeof levels / sizeof levels[0]; ++i) {
        write_noisy_cq(levels[i]);
        jugo_decode_t result;
        assert(jugo_decode_wav("build/noisy.wav", JUGO_FT8, &result, 1) == 1);
        assert(memcmp(payload, result.payload, sizeof payload) == 0);
        assert(fabs(result.snr_db - levels[i]) <= 1);
    }
    assert(remove("build/clean.wav") == 0);
    assert(remove("build/noisy.wav") == 0);
}
