/* Two messages, one random key. The attacker sees only the ciphertexts and guesses
 * how the first message starts. Usage: nonce_reuse GUESS */
#include <stdio.h>
#include <string.h>
#include "chacha20.h"
#define LENGTH 29
static int random_bytes(uint8_t *out, size_t length) {
    FILE *file = fopen("/dev/urandom", "rb");
    if (file == NULL) return 0;
    size_t count = fread(out, 1, length, file);
    fclose(file);
    return count == length;
}
/* c1 ^ c2 ^ guess. No key here: it cancels when both messages used the same keystream. */
static void attack(const char *label, const uint8_t *c1, const uint8_t *c2, const char *guess) {
    printf("%s \"", label);
    for (size_t i = 0; i < LENGTH && guess[i] != '\0'; ++i) {
        uint8_t byte = (uint8_t)(c1[i] ^ c2[i] ^ (uint8_t)guess[i]);
        putchar(byte >= 0x20 && byte < 0x7f ? byte : '.');
    }
    puts("\"");
}
int main(int argc, char **argv) {
    const char *guess = argc > 1 ? argv[1] : "attack";
    uint8_t key[32], nonce[12], other_nonce[12];
    uint8_t c1[LENGTH + 1] = "attack starts at six tomorrow";
    uint8_t c2[LENGTH + 1] = "meeting moved to the old pier";
    uint8_t c3[LENGTH + 1];
    memcpy(c3, c2, sizeof(c2));
    if (!random_bytes(key, sizeof(key)) || !random_bytes(nonce, sizeof(nonce))) {
        fputs("could not read /dev/urandom\n", stderr);
        return 1;
    }
    memcpy(other_nonce, nonce, sizeof(nonce));
    other_nonce[0] ^= 1;
    if (chacha20_xor(c1, sizeof(c1), LENGTH, key, nonce, 1) != LAB_OK ||
        chacha20_xor(c2, sizeof(c2), LENGTH, key, nonce, 1) != LAB_OK ||
        chacha20_xor(c3, sizeof(c3), LENGTH, key, other_nonce, 1) != LAB_OK) return 1;
    printf("guess for message 1:   \"%s\"\n", guess);
    attack("same nonce, message 2:", c1, c2, guess);
    attack("new nonce, message 2: ", c1, c3, guess);
    return 0;
}
