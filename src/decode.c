#include "jugo.h"

#include "snr.h"
#include <stdio.h>
#include <string.h>

enum { SAMPLE_RATE = 12000, MAX_CANDIDATES = 140, MIN_SCORE = 10, LDPC_ITERATIONS = 25 };

static uint16_t read_u16(const uint8_t *bytes)
{
    return bytes[0] | bytes[1] << 8;
}

static uint32_t read_u32(const uint8_t *bytes)
{
    return read_u16(bytes) | (uint32_t)read_u16(bytes + 2) << 16;
}

static int read_samples(FILE *file, monitor_t *monitor, int limit)
{
    uint8_t header[44];
    if (fread(header, 1, sizeof header, file) != sizeof header ||
        memcmp(header, "RIFF", 4) || memcmp(header + 8, "WAVEfmt ", 8) ||
        read_u32(header + 16) != 16 || read_u16(header + 20) != 1 ||
        read_u16(header + 22) != 1 || read_u32(header + 24) != SAMPLE_RATE ||
        read_u16(header + 32) != 2 || read_u16(header + 34) != 16 ||
        memcmp(header + 36, "data", 4))
        return JUGO_AUDIO_ERROR;

    uint32_t bytes = read_u32(header + 40);
    if (bytes % 2 || bytes / 2 > (uint32_t)limit)
        return JUGO_AUDIO_ERROR;

    enum { MAX_BLOCK = 1920 };
    if (monitor->block_size <= 0 || monitor->block_size > MAX_BLOCK)
        return JUGO_AUDIO_ERROR;

    size_t block_size = monitor->block_size;
    while (bytes > 0) {
        uint8_t raw[2 * MAX_BLOCK];
        float block[MAX_BLOCK];
        size_t length = bytes < 2 * block_size ? bytes : 2 * block_size;
        if (fread(raw, 1, length, file) != length)
            return JUGO_AUDIO_ERROR;
        if (length < 2 * block_size)
            break;
        for (size_t i = 0; i < block_size; ++i)
            block[i] = (int16_t)read_u16(raw + 2 * i) / 32768.0f;
        monitor_process(monitor, block);
        bytes -= length;
    }
    return JUGO_OK;
}

static int seen(const jugo_decode_t *results, int count, const uint8_t *payload)
{
    for (int i = 0; i < count; ++i)
        if (memcmp(results[i].payload, payload, JUGO_PAYLOAD_SIZE) == 0)
            return 1;
    return 0;
}

static int decode(const monitor_t *monitor, jugo_decode_t *results, int capacity)
{
    const ftx_waterfall_t *wf = &monitor->wf;
    ftx_candidate_t candidates[MAX_CANDIDATES];
    int found = ftx_find_candidates(wf, MAX_CANDIDATES, candidates, MIN_SCORE);
    int count = 0;
    for (int i = 0; i < found && count < capacity; ++i) {
        const ftx_candidate_t *candidate = &candidates[i];
        ftx_message_t message;
        ftx_decode_status_t status;
        if (!ftx_decode_candidate(wf, candidate, LDPC_ITERATIONS, &message, &status) ||
            seen(results, count, message.payload))
            continue;

        jugo_decode_t *result = &results[count++];
        memcpy(result->payload, message.payload, JUGO_PAYLOAD_SIZE);
        float bin = candidate->freq_offset + (float)candidate->freq_sub / wf->freq_osr;
        float block = candidate->time_offset + (float)candidate->time_sub / wf->time_osr;
        result->frequency_hz = (monitor->min_bin + bin) / monitor->symbol_period;
        result->time_offset_s = block * monitor->symbol_period;
        result->snr_db = estimate_snr(monitor, candidate, message.payload);
    }
    return count;
}

int jugo_decode_wav(const char *path, int mode, jugo_decode_t *results, int capacity)
{
    if (!path || !results || capacity <= 0 || (mode != JUGO_FT8 && mode != JUGO_FT4))
        return JUGO_INVALID;

    FILE *file = fopen(path, "rb");
    if (!file)
        return JUGO_AUDIO_ERROR;

    monitor_config_t config = {
        .f_min = 200, .f_max = 3000, .sample_rate = SAMPLE_RATE,
        .time_osr = 2, .freq_osr = 2,
        .protocol = mode == JUGO_FT4 ? FTX_PROTOCOL_FT4 : FTX_PROTOCOL_FT8
    };
    monitor_t monitor;
    monitor_init(&monitor, &config);
    float seconds = mode == JUGO_FT4 ? FT4_SLOT_TIME : FT8_SLOT_TIME;
    int status = read_samples(file, &monitor, seconds * SAMPLE_RATE);
    fclose(file);
    if (status == JUGO_OK && monitor.wf.num_blocks > 0)
        status = decode(&monitor, results, capacity);
    monitor_free(&monitor);
    return status;
}
