#ifndef JUGO_SNR_H
#define JUGO_SNR_H

#include <common/monitor.h>

__attribute__((visibility("hidden")))
float estimate_snr(const monitor_t *monitor, const ftx_candidate_t *candidate,
                   const uint8_t *payload);

#endif
