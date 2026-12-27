# ChaCha20 block function

`chacha20_quarter_round` mixes four 32-bit words with addition, XOR and rotation.
`chacha20_block` fills a 4x4 table with a constant, the key, a counter and the
nonce, runs 80 quarter rounds over its columns and diagonals, then adds the
starting table. That last addition matters: the rounds alone can be undone.

```sh
make chacha20-test
```

The tests use the RFC 8439 vectors from sections 2.1.1, 2.2.1 and 2.3.2. Checking
that another counter or nonce gives a different block is not enough: with one
diagonal missing, those two checks still pass and only the RFC block fails.

This is a study implementation. It produces keystream only, does not encrypt or
authenticate messages, and has had no side-channel analysis.
