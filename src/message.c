#include "jugo.h"

#include <ft8/message.h>
#include <string.h>

_Static_assert(JUGO_PAYLOAD_SIZE == FTX_PAYLOAD_LENGTH_BYTES, "payload size mismatch");
_Static_assert(JUGO_TEXT_SIZE == FTX_MAX_MESSAGE_LENGTH, "text size mismatch");

int jugo_pack(const char *text, uint8_t payload[JUGO_PAYLOAD_SIZE])
{
    if (!text || !payload)
        return JUGO_INVALID;

    ftx_message_t message = {0};
    if (ftx_message_encode(&message, NULL, text) != FTX_MESSAGE_RC_OK)
        return JUGO_MESSAGE_ERROR;

    memcpy(payload, message.payload, JUGO_PAYLOAD_SIZE);
    return JUGO_OK;
}

int jugo_unpack(const uint8_t payload[JUGO_PAYLOAD_SIZE], char *text, size_t capacity)
{
    if (!payload || !text)
        return JUGO_INVALID;

    ftx_message_t message = {0};
    memcpy(message.payload, payload, JUGO_PAYLOAD_SIZE);
    ftx_message_offsets_t offsets;
    char decoded[JUGO_TEXT_SIZE];
    if (ftx_message_decode(&message, NULL, decoded, &offsets) != FTX_MESSAGE_RC_OK)
        return JUGO_MESSAGE_ERROR;

    size_t length = strlen(decoded) + 1;
    if (length > capacity)
        return JUGO_NO_SPACE;

    memcpy(text, decoded, length);
    return JUGO_OK;
}
