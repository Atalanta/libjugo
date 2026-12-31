#ifndef JUGO_AUDIO_H
#define JUGO_AUDIO_H

#include "jugo.h"
#include <ft8/constants.h>

enum { SAMPLE_RATE = 12000, MAX_SYMBOL_SAMPLES = 1920 };

static inline int valid_mode(int mode)
{
    return mode == JUGO_FT8 || mode == JUGO_FT4;
}

static inline int slot_samples(int mode)
{
    return (mode == JUGO_FT4 ? FT4_SLOT_TIME : FT8_SLOT_TIME) * SAMPLE_RATE;
}

#endif
