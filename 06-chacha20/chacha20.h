#ifndef CHACHA20_H
#define CHACHA20_H
#include <stdint.h>
/* RFC 8439, section 2.1. Mixes four distinct words of the state in place. */
void chacha20_quarter_round(uint32_t *a, uint32_t *b, uint32_t *c, uint32_t *d);
/* RFC 8439, section 2.3. Writes 64 keystream bytes. Never reuse a (key, nonce, counter) triple. */
void chacha20_block(const uint8_t key[32], uint32_t counter, const uint8_t nonce[12], uint8_t out[64]);
#endif
