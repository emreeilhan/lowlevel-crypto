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
    uint8_t next_nonce[12];
    memcpy(next_nonce, nonce, sizeof(nonce));
    next_nonce[11] = 1;
    chacha20_block(key, 1, next_nonce, other);
    CHECK("another nonce gives another block", memcmp(block, other, sizeof(block)) != 0);

    /* Expected bytes from: openssl enc -chacha20 (same key, counter 1, same nonce) */
    const char message[] = "This message is longer than one block, so the counter has to move on to the next one.";
    const uint8_t ciphertext[] = {
        0x44, 0x99, 0x8e, 0x97, 0xf1, 0x56, 0x3c, 0x66, 0x23, 0x6e, 0xba, 0x7a, 0x83, 0x49, 0x02, 0xe4,
        0xab, 0xbe, 0x9a, 0xa0, 0x56, 0xb2, 0x48, 0x77, 0x6c, 0x43, 0xc4, 0xba, 0xac, 0xba, 0x09, 0x6e,
        0xb0, 0xee, 0x0b, 0x25, 0x6c, 0xb3, 0x8a, 0x7a, 0x7b, 0xe2, 0xa3, 0x6d, 0xbc, 0xab, 0x61, 0xcd,
        0xc0, 0x7c, 0xe8, 0xb4, 0xac, 0x36, 0x26, 0xd8, 0xb8, 0xf0, 0xf7, 0x87, 0x82, 0x3d, 0x53, 0x38,
        0x6f, 0xa8, 0xec, 0x19, 0x19, 0xa3, 0xd0, 0x6e, 0x8c, 0xa4, 0xc9, 0x90, 0x84, 0x4e, 0xc1, 0xa2,
        0xbd, 0x39, 0xad, 0xf1, 0x84};
    const size_t n = sizeof(message) - 1;
    uint8_t data[sizeof(message) + 1];
    memset(data, 0xa5, sizeof(data));
    memcpy(data, message, n);
    CHECK("encrypt", chacha20_xor(data, n, n, key, nonce, 1) == LAB_OK);
    CHECK("OpenSSL ciphertext", n == sizeof(ciphertext) && memcmp(data, ciphertext, n) == 0);
    CHECK("bytes after the message unchanged", data[n] == 0xa5 && data[n + 1] == 0xa5);
    CHECK("decrypt", chacha20_xor(data, n, n, key, nonce, 1) == LAB_OK && memcmp(data, message, n) == 0);

    int lengths_ok = 1;
    for (size_t length = 0; length <= 200; ++length) {
        uint8_t zeros[201] = {0}, expected_stream[256];
        for (uint32_t i = 0; i < 4; ++i) chacha20_block(key, 1 + i, nonce, expected_stream + 64 * i);
        if (chacha20_xor(zeros, sizeof(zeros), length, key, nonce, 1) != LAB_OK) lengths_ok = 0;
        if (memcmp(zeros, expected_stream, length) != 0 || zeros[length] != 0) lengths_ok = 0;
    }
    CHECK("every length from 0 to 200", lengths_ok);

    CHECK("zero length NULL data", chacha20_xor(NULL, 0, 0, key, nonce, 1) == LAB_OK);
    CHECK("NULL data", chacha20_xor(NULL, 1, 1, key, nonce, 1) == LAB_INVALID_ARGUMENT);
    CHECK("NULL key", chacha20_xor(data, n, n, NULL, nonce, 1) == LAB_INVALID_ARGUMENT);
    CHECK("NULL nonce", chacha20_xor(data, n, n, key, NULL, 1) == LAB_INVALID_ARGUMENT);
    CHECK("capacity", chacha20_xor(data, n - 1, n, key, nonce, 1) == LAB_CAPACITY_ERROR);
    CHECK("key overlap", chacha20_xor(data, n, n, data + 1, nonce, 1) == LAB_OVERLAP_ERROR);
    CHECK("nonce overlap", chacha20_xor(data, n, n, key, data + 1, 1) == LAB_OVERLAP_ERROR);
    CHECK("counter would wrap", chacha20_xor(data, n, n, key, nonce, UINT32_MAX) == LAB_LIMIT_ERROR);
    CHECK("errors leave data unchanged", memcmp(data, message, n) == 0);
    CHECK("last counter value is usable", chacha20_xor(data, n, 64, key, nonce, UINT32_MAX) == LAB_OK);
    chacha20_block(key, UINT32_MAX, nonce, block);
    int last_ok = 1;
    for (size_t i = 0; i < 64; ++i) if (data[i] != (uint8_t)((uint8_t)message[i] ^ block[i])) last_ok = 0;
    CHECK("last block uses the last counter", last_ok);

    /* Reusing a nonce removes the key from the ciphertexts; a fresh nonce does not. */
    uint8_t first[] = "attack starts at six tomorrow", second[] = "meeting moved to the old pier", fresh[sizeof(second)];
    uint8_t difference[sizeof(first)];
    memcpy(fresh, second, sizeof(second));
    for (size_t i = 0; i < sizeof(first); ++i) difference[i] = first[i] ^ second[i];
    CHECK("encrypt three messages",
          chacha20_xor(first, sizeof(first), sizeof(first), key, nonce, 1) == LAB_OK &&
          chacha20_xor(second, sizeof(second), sizeof(second), key, nonce, 1) == LAB_OK &&
          chacha20_xor(fresh, sizeof(fresh), sizeof(fresh), key, next_nonce, 1) == LAB_OK);
    int reused = 1, separate = 0;
    for (size_t i = 0; i < sizeof(first); ++i) {
        if ((first[i] ^ second[i]) != difference[i]) reused = 0;
        if ((first[i] ^ fresh[i]) != difference[i]) separate = 1;
    }
    CHECK("reused nonce leaks the difference", reused);
    CHECK("fresh nonce hides the difference", separate);
    return lab_test_finish("chacha20");
}
