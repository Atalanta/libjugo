#include <jugo.h>

#include <assert.h>
#include <string.h>

static void identify_caller_and_locator(void)
{
    const uint8_t cq[] = {0x00, 0x00, 0x00, 0x20, 0xe7, 0x00, 0x9d, 0x0f, 0x84, 0x88};
    jugo_message_t message;
    assert(jugo_unpack_message(cq, &message) == JUGO_OK);
    assert(message.kind == JUGO_STANDARD);
    assert(message.structured.to.kind == JUGO_CQ);
    assert(message.structured.from.kind == JUGO_CALL);
    assert(strcmp(message.structured.from.callsign, "2E0IHM") == 0);
    assert(message.structured.content.kind == JUGO_GRID);
    assert(strcmp(message.structured.content.grid, "IO90") == 0);
}

static jugo_structured_t standard(const char *text)
{
    uint8_t payload[JUGO_PAYLOAD_SIZE];
    jugo_message_t message;
    assert(jugo_pack(text, payload) == JUGO_OK);
    assert(jugo_unpack_message(payload, &message) == JUGO_OK);
    assert(message.kind == JUGO_STANDARD);
    return message.structured;
}

static void read_acknowledged_report(void)
{
    jugo_structured_t reply = standard("CT3MD 2E0IHM R-08");
    assert(reply.to.kind == JUGO_CALL);
    assert(strcmp(reply.to.callsign, "CT3MD") == 0);
    assert(strcmp(reply.from.callsign, "2E0IHM") == 0);
    assert(reply.content.kind == JUGO_REPORT);
    assert(reply.content.report == -8);
    assert(reply.content.acknowledged);
}

static void distinguish_rr73_from_a_locator(void)
{
    const uint8_t grid[] = {0x1c, 0xe0, 0x13, 0xa3, 0x1a, 0x9c, 0x00, 0x1f, 0x9d, 0x48};
    jugo_message_t message;
    assert(jugo_unpack_message(grid, &message) == JUGO_OK);
    assert(message.structured.content.kind == JUGO_GRID);
    assert(strcmp(message.structured.content.grid, "RR73") == 0);
    assert(!message.structured.content.acknowledged);
    assert(standard("2E0IHM CT3MD RR73").content.kind == JUGO_RR73);
    assert(standard("2E0IHM CT3MD RRR").content.kind == JUGO_RRR);
    assert(standard("2E0IHM CT3MD 73").content.kind == JUGO_73);
}

static void read_acknowledged_grid(void)
{
    const uint8_t grid[] = {0x1c, 0xe0, 0x13, 0xa3, 0x1a, 0x9c, 0x00, 0x3f, 0x9d, 0x48};
    jugo_message_t message;
    assert(jugo_unpack_message(grid, &message) == JUGO_OK);
    assert(message.structured.content.kind == JUGO_GRID);
    assert(message.structured.content.acknowledged);
    assert(strcmp(message.structured.content.grid, "RR73") == 0);
}

static void read_cq_qualifiers(void)
{
    jugo_address_t dx = standard("CQ DX CT3MD IM12").to;
    assert(dx.kind == JUGO_CQ_LETTERS);
    assert(strcmp(dx.letters, "DX") == 0);
    jugo_address_t frequency = standard("CQ 007 K3RW FN20").to;
    assert(frequency.kind == JUGO_CQ_NUMBER);
    assert(frequency.number == 7);
}

static void read_special_addressees(void)
{
    assert(standard("DE CT3MD IM12").to.kind == JUGO_DE);
    assert(standard("QRZ CT3MD IM12").to.kind == JUGO_QRZ);
}

static void read_nonstandard_cq(void)
{
    const uint8_t cq[] = {0x00, 0x00, 0x01, 0x16, 0x8e, 0xf9, 0x3d, 0x6a, 0x9c, 0x60};
    jugo_message_t message;
    assert(jugo_unpack_message(cq, &message) == JUGO_OK);
    assert(message.kind == JUGO_NONSTANDARD);
    assert(message.structured.to.kind == JUGO_CQ);
    assert(message.structured.from.kind == JUGO_CALL);
    assert(strcmp(message.structured.from.callsign, "GM7HGF/DE") == 0);
    assert(message.structured.content.kind == JUGO_EMPTY);
}

static void preserve_unresolved_calls(void)
{
    const uint8_t pair[] = {0x03, 0x89, 0xa3, 0x50, 0x14, 0xc8, 0x62, 0x1f, 0xa4, 0xc8};
    jugo_message_t message;
    assert(jugo_unpack_message(pair, &message) == JUGO_OK);
    assert(message.structured.to.kind == JUGO_HASH);
    assert(message.structured.to.hash.bits == 22);
    assert(message.structured.to.hash.value == 1645901);
    assert(message.structured.from.kind == JUGO_HASH);
    assert(message.structured.from.hash.bits == 22);
    assert(message.structured.from.hash.value == 660444);

    const uint8_t flipped[] = {0xab, 0xc0, 0x01, 0x16, 0x8e, 0xf9, 0x3d, 0x6a, 0x9e, 0x20};
    assert(jugo_unpack_message(flipped, &message) == JUGO_OK);
    assert(strcmp(message.structured.to.callsign, "GM7HGF/DE") == 0);
    assert(message.structured.from.kind == JUGO_HASH);
    assert(message.structured.from.hash.bits == 12);
    assert(message.structured.from.hash.value == 0xabc);
}

static void distinguish_free_text_from_a_call(void)
{
    const uint8_t text[] = {0x00, 0x00, 0x00, 0xf0, 0x49, 0x9c, 0xc7, 0xc7, 0x5e, 0x00};
    jugo_message_t message;
    assert(jugo_unpack_message(text, &message) == JUGO_OK);
    assert(message.kind == JUGO_FREE_TEXT);
    assert(strcmp(message.text, "CQ 2E0IHM") == 0);
    assert(standard("CQ 2E0IHM").to.kind == JUGO_CQ);
}

static void recover_telemetry_bytes(void)
{
    const uint8_t payload[] = {0xe2, 0x46, 0x8a, 0xcf, 0x13, 0x57, 0x9b, 0xde, 0x03, 0x40};
    const uint8_t expected[] = {0x71, 0x23, 0x45, 0x67, 0x89, 0xab, 0xcd, 0xef, 0x01};
    jugo_message_t message;
    assert(jugo_unpack_message(payload, &message) == JUGO_OK);
    assert(message.kind == JUGO_TELEMETRY);
    assert(memcmp(message.telemetry, expected, sizeof expected) == 0);
}

static void retain_unsupported_payloads(void)
{
    const uint8_t field_day[] = {0xab, 0xcd, 0xef, 0x12, 0x34, 0x56, 0x78, 0x90, 0x01, 0x00};
    jugo_message_t message;
    assert(jugo_unpack_message(field_day, &message) == JUGO_OK);
    assert(message.kind == JUGO_UNSUPPORTED);
    assert(message.i3 == 0 && message.n3 == 4);
    assert(memcmp(message.payload, field_day, sizeof field_day) == 0);
}

static void reject_a_cq_without_a_caller(void)
{
    const uint8_t empty_call[JUGO_PAYLOAD_SIZE] = {[9] = 0x60};
    jugo_message_t message = {.kind = JUGO_TELEMETRY};
    assert(jugo_unpack_message(empty_call, &message) == JUGO_MESSAGE_ERROR);
    assert(message.kind == JUGO_TELEMETRY);
}

static void reject_a_nonnumeric_report(void)
{
    const uint8_t payload[] = {0x1c, 0xe0, 0x13, 0xa3, 0x1a, 0x9c, 0x00, 0x1f, 0xff, 0xc8};
    jugo_message_t message;
    assert(jugo_unpack_message(payload, &message) == JUGO_MESSAGE_ERROR);
}

static void read_an_unacknowledged_report(void)
{
    jugo_content_t report = standard("2E0IHM CT3MD +05").content;
    assert(report.kind == JUGO_REPORT);
    assert(report.report == 5);
    assert(!report.acknowledged);
}

static void retain_the_portable_message_type(void)
{
    const uint8_t portable[] = {0x00, 0x00, 0x00, 0x20, 0xe7, 0x00, 0x9d, 0x4f, 0x84, 0x90};
    jugo_message_t message;
    assert(jugo_unpack_message(portable, &message) == JUGO_OK);
    assert(message.kind == JUGO_STANDARD && message.i3 == 2);
    assert(strcmp(message.structured.from.callsign, "2E0IHM/P") == 0);
}

static void reject_missing_arguments(void)
{
    const uint8_t payload[JUGO_PAYLOAD_SIZE] = {0};
    jugo_message_t message;
    assert(jugo_unpack_message(NULL, &message) == JUGO_INVALID);
    assert(jugo_unpack_message(payload, NULL) == JUGO_INVALID);
}

int main(void)
{
    identify_caller_and_locator();
    read_acknowledged_report();
    distinguish_rr73_from_a_locator();
    read_acknowledged_grid();
    read_cq_qualifiers();
    read_special_addressees();
    read_nonstandard_cq();
    preserve_unresolved_calls();
    distinguish_free_text_from_a_call();
    recover_telemetry_bytes();
    retain_unsupported_payloads();
    reject_a_cq_without_a_caller();
    reject_a_nonnumeric_report();
    read_an_unacknowledged_report();
    retain_the_portable_message_type();
    reject_missing_arguments();
}
