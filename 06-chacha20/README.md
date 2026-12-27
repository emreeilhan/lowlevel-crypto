# ChaCha20

`chacha20_quarter_round` mixes four 32-bit words with addition, XOR and rotation.
`chacha20_block` fills a 4x4 table with a constant, the key, a counter and the
nonce, runs 80 quarter rounds over its columns and diagonals, then adds the
starting table. That last addition matters: the rounds alone can be undone.
`chacha20_xor` XORs a message with those blocks, so the same call decrypts.

```sh
make chacha20-test
```

The tests use the RFC 8439 vectors from sections 2.1.1, 2.2.1 and 2.3.2. Checking
that another counter or nonce gives a different block is not enough: with one
diagonal missing, those two checks still pass and only the RFC block fails.

The encryption test compares an 85-byte message with OpenSSL's output.

## Using a nonce twice

```sh
make nonce-reuse
make nonce-reuse GUESS="attack starts"
```

The demo encrypts two messages with a random key. The attacker sees only the two
ciphertexts and guesses how the first message starts. With the same nonce, both
messages were XORed with the same bytes, so `c1 ^ c2 ^ guess` prints the start of
the second message. With a different nonce the same guess prints noise. The key
is never used in the attack, so a stronger key would not help.

This is a study implementation. It does not authenticate messages, and it has had
no side-channel analysis.
