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

int main(void)
{
    identify_caller_and_locator();
}
