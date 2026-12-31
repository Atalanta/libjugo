#ifndef JUGO_H
#define JUGO_H

#include <stdint.h>

enum { JUGO_PAYLOAD_SIZE = 10 };

int jugo_pack(const char *text, uint8_t payload[JUGO_PAYLOAD_SIZE]);

#endif
