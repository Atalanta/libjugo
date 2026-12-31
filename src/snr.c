#include "snr.h"

#include <ft8/encode.h>
#include <math.h>
#include <stdlib.h>

static int compare(const void *left, const void *right)
{
    float a = *(const float *)left;
    float b = *(const float *)right;
    return (a > b) - (a < b);
}

static float power(const ftx_waterfall_t *wf, const ftx_candidate_t *candidate,
                   int block, int bin)
{
    int row = (block * wf->time_osr + candidate->time_sub) * wf->freq_osr
              + candidate->freq_sub;
    return powf(10, WF_ELEM_MAG(wf->mag[row * wf->num_bins + bin]) / 10);
}

static double signal_power(const ftx_waterfall_t *wf, const ftx_candidate_t *candidate,
                           const uint8_t *payload)
{
    uint8_t tones[FT4_NN];
    bool ft4 = wf->protocol == FTX_PROTOCOL_FT4;
    if (ft4)
        ft4_encode(payload, tones);
    else
        ft8_encode(payload, tones);

    int first = ft4 ? 1 : 0;
    int end = ft4 ? FT4_NN - 1 : FT8_NN;
    double total = 0;
    int count = 0;
    for (int i = first; i < end; ++i) {
        int block = candidate->time_offset + i;
        int bin = candidate->freq_offset + tones[i];
        if (block < 0 || block >= wf->num_blocks || bin < 0 || bin >= wf->num_bins)
            continue;
        total += power(wf, candidate, block, bin);
        ++count;
    }
    return count ? total / count : NAN;
}

static double noise_power(const ftx_waterfall_t *wf, const ftx_candidate_t *candidate)
{
    enum { MAX_BLOCKS = 156, MAX_BINS = 7 * 8 };
    float column[MAX_BLOCKS], medians[MAX_BINS];
    int blocks = wf->num_blocks;
    if (blocks < 1 || blocks > MAX_BLOCKS)
        return NAN;

    int width = wf->protocol == FTX_PROTOCOL_FT4 ? 4 : 8;
    int count = 0;
    for (int offset = -3 * width; offset < 4 * width; ++offset) {
        if (offset >= -2 && offset < width + 3)
            continue;
        int bin = candidate->freq_offset + offset;
        if (bin < 0 || bin >= wf->num_bins)
            continue;
        for (int i = 0; i < blocks; ++i)
            column[i] = power(wf, candidate, i, bin);
        qsort(column, blocks, sizeof column[0], compare);
        medians[count++] = (column[(blocks - 1) / 2] + column[blocks / 2]) / 2;
    }
    if (count == 0)
        return NAN;
    qsort(medians, count, sizeof medians[0], compare);
    const double quartile_correction_db = 2.094;
    return medians[(count - 1) / 4] * pow(10, quartile_correction_db / 10);
}

float estimate_snr(const monitor_t *monitor, const ftx_candidate_t *candidate,
                   const uint8_t *payload)
{
    const double reference_hz = 2500;
    const double signal_loss_db = 1.75;
    const ftx_waterfall_t *wf = &monitor->wf;
    double ratio = signal_power(wf, candidate, payload) / noise_power(wf, candidate) - 1;
    double hann_hz = 1.5 / (monitor->symbol_period * wf->freq_osr);
    if (ratio < 0.001)
        ratio = 0.001;
    return 10 * log10(ratio * hann_hz / reference_hz) + signal_loss_db;
}
