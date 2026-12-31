#include "audio.h"

#include <ft8/encode.h>
#include <math.h>
#include <stdio.h>

enum { LEAD = SAMPLE_RATE / 2 };
static const double tau = 6.283185307179586;

static void write_u16(FILE *file, uint16_t value)
{
    fputc(value & 255, file);
    fputc(value >> 8, file);
}

static void write_u32(FILE *file, uint32_t value)
{
    write_u16(file, value & 65535);
    write_u16(file, value >> 16);
}

static void write_header(FILE *file, int samples)
{
    fputs("RIFF", file);
    write_u32(file, 36 + 2 * samples);
    fputs("WAVEfmt ", file);
    write_u32(file, 16);
    write_u16(file, 1);
    write_u16(file, 1);
    write_u32(file, SAMPLE_RATE);
    write_u32(file, 2 * SAMPLE_RATE);
    write_u16(file, 2);
    write_u16(file, 16);
    fputs("data", file);
    write_u32(file, 2 * samples);
}

static void gaussian_pulse(double *pulse, int length, double bt)
{
    double scale = 5.336446 * bt;
    for (int i = 0; i < 3 * length; ++i) {
        double t = (double)i / length - 1.5;
        pulse[i] = (erf(scale * (t + 0.5)) - erf(scale * (t - 0.5))) / 2;
    }
}

static double envelope(int sample, int total, int ramp)
{
    int remaining = total - 1 - sample;
    int edge = sample < remaining ? sample : remaining;
    return edge < ramp ? (1 - cos(tau * edge / (4 * ramp))) / 2 : 1;
}

static void write_signal(FILE *file, const uint8_t *payload, int mode, float frequency)
{
    uint8_t tones[FT4_NN];
    int ft4 = mode == JUGO_FT4;
    int symbols = ft4 ? FT4_NN : FT8_NN;
    int length = lround((ft4 ? FT4_SYMBOL_PERIOD : FT8_SYMBOL_PERIOD) * SAMPLE_RATE);
    int samples = slot_samples(mode) - SAMPLE_RATE;
    if (ft4)
        ft4_encode(payload, tones);
    else
        ft8_encode(payload, tones);

    double pulse[3 * MAX_SYMBOL_SAMPLES];
    gaussian_pulse(pulse, length, ft4 ? 1 : 2);
    write_header(file, samples);
    for (int i = 0; i < LEAD; ++i)
        write_u16(file, 0);

    double phase = 0;
    int ramp = length / 8;
    for (int i = 0; i < symbols; ++i) {
        int previous = tones[i == 0 ? i : i - 1];
        int next = tones[i + 1 == symbols ? i : i + 1];
        for (int j = 0; j < length; ++j) {
            double tone = previous * pulse[2 * length + j] +
                          tones[i] * pulse[length + j] + next * pulse[j];
            double gain = envelope(i * length + j, symbols * length, ramp);
            write_u16(file, (int16_t)lround(0.2 * 32767 * gain * sin(phase)));
            phase = fmod(phase + tau * (frequency / SAMPLE_RATE + tone / length), tau);
        }
    }
    for (int i = LEAD + symbols * length; i < samples; ++i)
        write_u16(file, 0);
}

int jugo_encode_wav(const uint8_t payload[JUGO_PAYLOAD_SIZE], int mode,
                    float frequency_hz, const char *path)
{
    if (!payload || !path || !valid_mode(mode) ||
        !isfinite(frequency_hz) || frequency_hz < 0 || frequency_hz >= SAMPLE_RATE / 2)
        return JUGO_INVALID;

    FILE *file = fopen(path, "wb");
    if (!file)
        return JUGO_AUDIO_ERROR;
    write_signal(file, payload, mode, frequency_hz);
    int failed = ferror(file);
    if (fclose(file) != 0 || failed)
        return JUGO_AUDIO_ERROR;
    return JUGO_OK;
}
