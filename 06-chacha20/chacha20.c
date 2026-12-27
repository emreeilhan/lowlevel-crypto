#include "chacha20.h"
/* n must be 1..31: shifting a 32-bit value by 32 is undefined in C. */
static uint32_t rotl32(uint32_t x, unsigned n) {
    return (x << n) | (x >> (32 - n));
}
void chacha20_quarter_round(uint32_t *a, uint32_t *b, uint32_t *c, uint32_t *d) {
    *a += *b; *d ^= *a; *d = rotl32(*d, 16);
    *c += *d; *b ^= *c; *b = rotl32(*b, 12);
    *a += *b; *d ^= *a; *d = rotl32(*d, 8);
    *c += *d; *b ^= *c; *b = rotl32(*b, 7);
}
/* Little-endian: the first byte is the lowest 8 bits of the word. */
static uint32_t load32_le(const uint8_t *p) {
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}
static void store32_le(uint8_t *p, uint32_t x) {
    for (int i = 0; i < 4; ++i) p[i] = (uint8_t)(x >> (8 * i));
}
static void mix(uint32_t s[16], int a, int b, int c, int d) {
    chacha20_quarter_round(&s[a], &s[b], &s[c], &s[d]);
}
void chacha20_block(const uint8_t key[32], uint32_t counter, const uint8_t nonce[12], uint8_t out[64]) {
    /* "expand 32-byte k" */
    uint32_t start[16] = {0x61707865, 0x3320646e, 0x79622d32, 0x6b206574};
    uint32_t s[16];
    for (int i = 0; i < 8; ++i) start[4 + i] = load32_le(key + 4 * i);
    start[12] = counter;
    for (int i = 0; i < 3; ++i) start[13 + i] = load32_le(nonce + 4 * i);
    for (int i = 0; i < 16; ++i) s[i] = start[i];
    for (int round = 0; round < 10; ++round) {
        mix(s, 0, 4,  8, 12);
        mix(s, 1, 5,  9, 13);
        mix(s, 2, 6, 10, 14);
        mix(s, 3, 7, 11, 15);
        mix(s, 0, 5, 10, 15);
        mix(s, 1, 6, 11, 12);
        mix(s, 2, 7,  8, 13);
        mix(s, 3, 4,  9, 14);
    }
    /* Without this addition the rounds could be run backwards to recover the key. */
    for (int i = 0; i < 16; ++i) store32_le(out + 4 * i, s[i] + start[i]);
}
