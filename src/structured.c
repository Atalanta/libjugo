#include "jugo.h"

#include <ft8/message.h>
#include <string.h>

int jugo_unpack_message(const uint8_t payload[JUGO_PAYLOAD_SIZE], jugo_message_t *result)
{
    if (!payload || !result)
        return JUGO_INVALID;

    ftx_message_t message = {0};
    memcpy(message.payload, payload, JUGO_PAYLOAD_SIZE);
    if (ftx_message_get_type(&message) != FTX_MESSAGE_TYPE_STANDARD)
        return JUGO_MESSAGE_ERROR;

    char to[14], from[14], extra[7];
    ftx_field_t fields[FTX_MAX_MESSAGE_FIELDS];
    if (ftx_message_decode_std(&message, NULL, to, from, extra, fields) != FTX_MESSAGE_RC_OK)
        return JUGO_MESSAGE_ERROR;
    if (strcmp(to, "CQ") || fields[1] != FTX_FIELD_CALL || fields[2] != FTX_FIELD_GRID || strlen(extra) != 4)
        return JUGO_MESSAGE_ERROR;

    jugo_message_t decoded = {.kind = JUGO_STANDARD};
    decoded.structured.to.kind = JUGO_CQ;
    decoded.structured.from.kind = JUGO_CALL;
    strcpy(decoded.structured.from.callsign, from);
    decoded.structured.content.kind = JUGO_GRID;
    strcpy(decoded.structured.content.grid, extra);
    *result = decoded;
    return JUGO_OK;
}
