#ifndef JUGO_H
#define JUGO_H

#include <stdint.h>
#include <stddef.h>

enum { JUGO_PAYLOAD_SIZE = 10, JUGO_TEXT_SIZE = 35 };
enum { JUGO_OK = 0, JUGO_INVALID = -1, JUGO_MESSAGE_ERROR = -2, JUGO_NO_SPACE = -3 };

int jugo_pack(const char *text, uint8_t payload[JUGO_PAYLOAD_SIZE]);
int jugo_unpack(const uint8_t payload[JUGO_PAYLOAD_SIZE], char *text, size_t capacity);

#endif
