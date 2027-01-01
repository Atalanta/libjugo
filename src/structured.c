#include "jugo.h"

#include <ft8/message.h>
#include <stdlib.h>
#include <string.h>

static bool address(jugo_address_t *out, ftx_field_t field, const char *value)
{
    if (field == FTX_FIELD_CALL) {
        out->kind = JUGO_CALL;
        strcpy(out->callsign, value);
    } else if (field == FTX_FIELD_TOKEN_WITH_ARG) {
        const char *qualifier = value + 3;
        if (*qualifier >= '0' && *qualifier <= '9') {
            out->kind = JUGO_CQ_NUMBER;
            out->number = (uint16_t)strtol(qualifier, NULL, 10);
        } else {
            out->kind = JUGO_CQ_LETTERS;
            strcpy(out->letters, qualifier);
        }
    } else if (strcmp(value, "CQ") == 0)
        out->kind = JUGO_CQ;
    else if (strcmp(value, "DE") == 0)
        out->kind = JUGO_DE;
    else if (strcmp(value, "QRZ") == 0)
        out->kind = JUGO_QRZ;
    else
        return false;
    return true;
}

static bool content(jugo_content_t *out, ftx_field_t field, const char *value)
{
    if (field == FTX_FIELD_GRID) {
        out->kind = JUGO_GRID;
        out->acknowledged = strncmp(value, "R ", 2) == 0;
        memcpy(out->grid, value + 2 * out->acknowledged, sizeof out->grid);
    } else if (field == FTX_FIELD_RST) {
        out->kind = JUGO_REPORT;
        out->acknowledged = value[0] == 'R';
        out->report = (int16_t)strtol(value + out->acknowledged, NULL, 10);
    } else if (field == FTX_FIELD_TOKEN && strcmp(value, "RRR") == 0)
        out->kind = JUGO_RRR;
    else if (field == FTX_FIELD_TOKEN && strcmp(value, "RR73") == 0)
        out->kind = JUGO_RR73;
    else if (field == FTX_FIELD_TOKEN && strcmp(value, "73") == 0)
        out->kind = JUGO_73;
    else
        return false;
    return true;
}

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

    jugo_message_t decoded = {.kind = JUGO_STANDARD};
    jugo_structured_t *body = &decoded.structured;
    if (fields[1] != FTX_FIELD_CALL ||
        !address(&body->to, fields[0], to) ||
        !address(&body->from, fields[1], from) ||
        !content(&body->content, fields[2], extra))
        return JUGO_MESSAGE_ERROR;

    *result = decoded;
    return JUGO_OK;
}
