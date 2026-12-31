#include <jugo.h>

#include <assert.h>
#include <string.h>

static const uint8_t cq[] = {
    0x00, 0x00, 0x00, 0x20, 0xe7, 0x00, 0x9d, 0x0f, 0x84, 0x88
};

static void pack_known_cq(void)
{
    uint8_t payload[JUGO_PAYLOAD_SIZE];
    assert(jugo_pack("CQ 2E0IHM IO90", payload) == 0);
    assert(memcmp(payload, cq, sizeof cq) == 0);
}

static void reject_unencodable_message(void)
{
    uint8_t payload[JUGO_PAYLOAD_SIZE] = {0};
    assert(jugo_pack("THIS TEXT IS FAR TOO LONG FOR FT8", payload) == JUGO_MESSAGE_ERROR);
    assert(jugo_pack(NULL, payload) == JUGO_INVALID);
    assert(jugo_pack("CQ 2E0IHM IO90", NULL) == JUGO_INVALID);
}

static void unpack_into_exact_space(void)
{
    char text[sizeof "CQ 2E0IHM IO90"];
    assert(jugo_unpack(cq, text, sizeof text) == JUGO_OK);
    assert(strcmp(text, "CQ 2E0IHM IO90") == 0);
}

static void reject_short_buffer_without_writing(void)
{
    char text[sizeof "CQ 2E0IHM IO90" - 1] = "untouched";
    assert(jugo_unpack(cq, text, sizeof text) == JUGO_NO_SPACE);
    assert(strcmp(text, "untouched") == 0);
    assert(jugo_unpack(NULL, text, sizeof text) == JUGO_INVALID);
    assert(jugo_unpack(cq, NULL, 0) == JUGO_INVALID);
}

int main(void)
{
    pack_known_cq();
    reject_unencodable_message();
    unpack_into_exact_space();
    reject_short_buffer_without_writing();
}
