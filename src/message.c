#include "jugo.h"

#include <ft8/message.h>
#include <string.h>

_Static_assert(JUGO_PAYLOAD_SIZE == FTX_PAYLOAD_LENGTH_BYTES, "payload size mismatch");

int jugo_pack(const char *text, uint8_t payload[JUGO_PAYLOAD_SIZE])
{
    ftx_message_t message = {0};
    if (ftx_message_encode(&message, NULL, text) != FTX_MESSAGE_RC_OK)
        return -1;

    memcpy(payload, message.payload, JUGO_PAYLOAD_SIZE);
    return 0;
}
