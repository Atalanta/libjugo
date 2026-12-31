#include <jugo.h>

#include <assert.h>
#include <math.h>
#include <string.h>

_Static_assert(sizeof(jugo_decode_t) == 24, "decode stride");
_Static_assert(offsetof(jugo_decode_t, payload) == 0, "payload offset");
_Static_assert(offsetof(jugo_decode_t, frequency_hz) == 12, "frequency offset");
_Static_assert(offsetof(jugo_decode_t, time_offset_s) == 16, "time offset");
_Static_assert(offsetof(jugo_decode_t, snr_db) == 20, "SNR offset");

static void expect_signal(const jugo_decode_t *results, int count,
                          const char *message, float frequency)
{
    for (int i = 0; i < count; ++i) {
        char text[JUGO_TEXT_SIZE];
        assert(jugo_unpack(results[i].payload, text, sizeof text) == JUGO_OK);
        if (strcmp(text, message) == 0) {
            assert(fabsf(results[i].frequency_hz - frequency) <= 3);
            assert(isfinite(results[i].time_offset_s));
            return;
        }
    }
    assert(0 && "expected message missing");
}

static void decode_ft8(const char *path)
{
    jugo_decode_t results[10];
    int count = jugo_decode_wav(path, JUGO_FT8, results, 10);
    assert(count == 4);
    expect_signal(results, count, "CQ TA6CQ KN70", 683);
    expect_signal(results, count, "OH3NIV ZS6S -03", 989);
    expect_signal(results, count, "CQ R7IW LN35", 1291);
    expect_signal(results, count, "CQ DX R6WA LN32", 2096);
}

static void respect_capacity(const char *path)
{
    jugo_decode_t results[2] = {0};
    results[1].frequency_hz = -1;
    assert(jugo_decode_wav(path, JUGO_FT8, results, 1) == 1);
    assert(results[1].frequency_hz == -1);
    assert(jugo_decode_wav(path, JUGO_FT8, results, 0) == JUGO_INVALID);
    assert(jugo_decode_wav(path, JUGO_FT8, NULL, 1) == JUGO_INVALID);
}

static void decode_ft4(void)
{
    jugo_decode_t results[4];
    const char *path = "tests/fixtures/reply_800hz_snr-14.wav";
    assert(jugo_decode_wav(path, JUGO_FT4, results, 4) == 1);
    expect_signal(results, 1, "G4ABC 2E0IHM -12", 800);
    assert(jugo_decode_wav(path, JUGO_FT8, results, 4) == 0);
}

static void estimate_snr(const char *path, float nominal)
{
    jugo_decode_t result;
    assert(jugo_decode_wav(path, JUGO_FT4, &result, 1) == 1);
    assert(fabsf(result.snr_db - nominal) <= 3);
}

static void reject_invalid_recordings(const char *path)
{
    jugo_decode_t result;
    assert(jugo_decode_wav(path, 99, &result, 1) == JUGO_INVALID);
    assert(jugo_decode_wav(NULL, JUGO_FT8, &result, 1) == JUGO_INVALID);
    assert(jugo_decode_wav(path, JUGO_FT4, &result, 1) == JUGO_AUDIO_ERROR);
    assert(jugo_decode_wav("missing.wav", JUGO_FT8, &result, 1) == JUGO_AUDIO_ERROR);
    assert(jugo_decode_wav("Makefile", JUGO_FT8, &result, 1) == JUGO_AUDIO_ERROR);
}

int main(int argc, char **argv)
{
    assert(argc == 2);
    decode_ft8(argv[1]);
    respect_capacity(argv[1]);
    decode_ft4();
    estimate_snr("tests/fixtures/cq_1500hz_snr-08.wav", -8);
    estimate_snr("tests/fixtures/reply_800hz_snr-14.wav", -14);
    estimate_snr("tests/fixtures/rr73_2200hz_snr+00.wav", 0);
    reject_invalid_recordings(argv[1]);
}
