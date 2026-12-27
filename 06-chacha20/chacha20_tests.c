#include "chacha20.h"
#include "../include/lab_test.h"
static void check_word(const char *name, uint32_t actual, uint32_t expected) {
    CHECK(name, actual == expected);
    if (actual != expected)
        fprintf(stderr, "      expected %08lx, got %08lx\n", (unsigned long)expected, (unsigned long)actual);
}
int main(void) {
    /* RFC 8439, section 2.1.1 */
    uint32_t a = 0x11111111, b = 0x01020304, c = 0x9b8d6f43, d = 0x01234567;
    chacha20_quarter_round(&a, &b, &c, &d);
    check_word("quarter round a", a, 0xea2a92f4);
    check_word("quarter round b", b, 0xcb1cf8ce);
    check_word("quarter round c", c, 0x4581472e);
    check_word("quarter round d", d, 0x5881c4bb);

    /* RFC 8439, section 2.2.1: words 2, 7, 8 and 13 change, the other twelve do not. */
    uint32_t state[16] = {
        0x879531e0, 0xc5ecf37d, 0x516461b1, 0xc9a62f8a,
        0x44c20ef3, 0x3390af7f, 0xd9fc690b, 0x2a5f714c,
        0x53372767, 0xb00a5631, 0x974c541a, 0x359e9963,
        0x5c971061, 0x3d631689, 0x2098d9d6, 0x91dbd320};
    uint32_t expected[16];
    memcpy(expected, state, sizeof(state));
    expected[2] = 0xbdb886dc;
    expected[7] = 0xcfacafd2;
    expected[8] = 0xe46bea80;
    expected[13] = 0xccc07c79;
    chacha20_quarter_round(&state[2], &state[7], &state[8], &state[13]);
    CHECK("quarter round on the full state", memcmp(state, expected, sizeof(state)) == 0);

    /* RFC 8439, section 2.3.2 */
    uint8_t key[32], block[64], other[64];
    for (size_t i = 0; i < sizeof(key); ++i) key[i] = (uint8_t)i;
    uint8_t nonce[12] = {0, 0, 0, 0x09, 0, 0, 0, 0x4a, 0, 0, 0, 0};
    const uint8_t keystream[64] = {
        0x10, 0xf1, 0xe7, 0xe4, 0xd1, 0x3b, 0x59, 0x15, 0x50, 0x0f, 0xdd, 0x1f, 0xa3, 0x20, 0x71, 0xc4,
        0xc7, 0xd1, 0xf4, 0xc7, 0x33, 0xc0, 0x68, 0x03, 0x04, 0x22, 0xaa, 0x9a, 0xc3, 0xd4, 0x6c, 0x4e,
        0xd2, 0x82, 0x64, 0x46, 0x07, 0x9f, 0xaa, 0x09, 0x14, 0xc2, 0xd7, 0x05, 0xd9, 0x8b, 0x02, 0xa2,
        0xb5, 0x12, 0x9c, 0xd1, 0xde, 0x16, 0x4e, 0xb9, 0xcb, 0xd0, 0x83, 0xe8, 0xa2, 0x50, 0x3c, 0x4e};
    chacha20_block(key, 1, nonce, block);
    CHECK("RFC keystream block", memcmp(block, keystream, sizeof(block)) == 0);
    chacha20_block(key, 2, nonce, other);
    CHECK("next counter gives another block", memcmp(block, other, sizeof(block)) != 0);
    nonce[11] = 1;
    chacha20_block(key, 1, nonce, other);
    CHECK("another nonce gives another block", memcmp(block, other, sizeof(block)) != 0);
    return lab_test_finish("chacha20");
}
