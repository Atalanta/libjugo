#include "jugo.h"

#include <ft8/message.h>
#include <stdlib.h>
#include <string.h>

static uint32_t bits(const uint8_t *payload, unsigned start, unsigned width)
{
    uint32_t value = 0;
    for (unsigned i = start; i < start + width; ++i)
        value = (value << 1) | ((payload[i / 8] >> (7 - i % 8)) & 1u);
    return value;
}

static void unresolved_call(jugo_address_t *out, const ftx_message_t *message, unsigned position)
{
    enum { TOKEN_COUNT = 2063592, CALL_BITS = 28, SUFFIX_BITS = 1 };
    out->kind = JUGO_HASH;
    if (ftx_message_get_type(message) == FTX_MESSAGE_TYPE_NONSTD_CALL) {
        out->hash.bits = 12;
        out->hash.value = bits(message->payload, 0, 12);
    } else {
        unsigned start = position * (CALL_BITS + SUFFIX_BITS);
        out->hash.bits = 22;
        out->hash.value = bits(message->payload, start, CALL_BITS) - TOKEN_COUNT;
    }
}

static bool address(jugo_address_t *out, ftx_field_t field, const char *value,
                    const ftx_message_t *message, unsigned position)
{
    if (field == FTX_FIELD_CALL && strcmp(value, "<...>") == 0) {
        unresolved_call(out, message, position);
    } else if (field == FTX_FIELD_CALL) {
        if (!*value)
            return false;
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
    if (field == FTX_FIELD_NONE)
        out->kind = JUGO_EMPTY;
    else if (field == FTX_FIELD_GRID) {
        out->kind = JUGO_GRID;
        out->acknowledged = strncmp(value, "R ", 2) == 0;
        memcpy(out->grid, value + 2 * out->acknowledged, sizeof out->grid);
    } else if (field == FTX_FIELD_RST) {
        out->kind = JUGO_REPORT;
        out->acknowledged = value[0] == 'R';
        const char *number = value + out->acknowledged;
        char *end;
        out->report = (int16_t)strtol(number, &end, 10);
        return end != number && *end == '\0';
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

static bool structured(const ftx_message_t *message, jugo_message_t *out)
{
    char to[14], from[14], extra[7];
    ftx_field_t fields[FTX_MAX_MESSAGE_FIELDS];
    ftx_message_rc_t rc = out->kind == JUGO_STANDARD
        ? ftx_message_decode_std(message, NULL, to, from, extra, fields)
        : ftx_message_decode_nonstd(message, NULL, to, from, extra, fields);
    jugo_structured_t *body = &out->structured;
    return rc == FTX_MESSAGE_RC_OK && fields[1] == FTX_FIELD_CALL &&
           address(&body->to, fields[0], to, message, 0) &&
           address(&body->from, fields[1], from, message, 1) &&
           content(&body->content, fields[2], extra);
}

int jugo_unpack_message(const uint8_t payload[JUGO_PAYLOAD_SIZE], jugo_message_t *result)
{
    if (!payload || !result)
        return JUGO_INVALID;

    ftx_message_t message = {0};
    memcpy(message.payload, payload, JUGO_PAYLOAD_SIZE);
    jugo_message_t decoded = {0};
    decoded.i3 = ftx_message_get_i3(&message);
    if (decoded.i3 == 0)
        decoded.n3 = ftx_message_get_n3(&message);
    ftx_message_type_t type = ftx_message_get_type(&message);
    switch (type) {
    case FTX_MESSAGE_TYPE_STANDARD:
    case FTX_MESSAGE_TYPE_NONSTD_CALL:
        decoded.kind = type == FTX_MESSAGE_TYPE_STANDARD ? JUGO_STANDARD : JUGO_NONSTANDARD;
        if (!structured(&message, &decoded))
            return JUGO_MESSAGE_ERROR;
        break;
    case FTX_MESSAGE_TYPE_FREE_TEXT:
        decoded.kind = JUGO_FREE_TEXT;
        ftx_message_decode_free(&message, decoded.text);
        break;
    case FTX_MESSAGE_TYPE_TELEMETRY:
        decoded.kind = JUGO_TELEMETRY;
        ftx_message_decode_telemetry(&message, decoded.telemetry);
        break;
    default:
        decoded.kind = JUGO_UNSUPPORTED;
        memcpy(decoded.payload, payload, JUGO_PAYLOAD_SIZE);
        break;
    }

    *result = decoded;
    return JUGO_OK;
}
