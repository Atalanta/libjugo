#include "jugo.h"

#include <ft8/message.h>
#include <stdlib.h>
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
    if (fields[1] != FTX_FIELD_CALL)
        return JUGO_MESSAGE_ERROR;

    jugo_message_t decoded = {.kind = JUGO_STANDARD};
    if (fields[0] == FTX_FIELD_CALL) {
        decoded.structured.to.kind = JUGO_CALL;
        strcpy(decoded.structured.to.callsign, to);
    } else if (strcmp(to, "CQ") == 0)
        decoded.structured.to.kind = JUGO_CQ;
    else
        return JUGO_MESSAGE_ERROR;

    decoded.structured.from.kind = JUGO_CALL;
    strcpy(decoded.structured.from.callsign, from);
    jugo_content_t *content = &decoded.structured.content;
    if (fields[2] == FTX_FIELD_GRID && strlen(extra) == 4) {
        content->kind = JUGO_GRID;
        strcpy(content->grid, extra);
    } else if (fields[2] == FTX_FIELD_RST) {
        content->kind = JUGO_REPORT;
        content->acknowledged = extra[0] == 'R';
        content->report = (int16_t)strtol(extra + content->acknowledged, NULL, 10);
    } else
        return JUGO_MESSAGE_ERROR;
    *result = decoded;
    return JUGO_OK;
}
