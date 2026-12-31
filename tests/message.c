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

int main(void)
{
    pack_known_cq();
}
