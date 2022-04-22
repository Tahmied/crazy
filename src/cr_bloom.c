#include "cr_bloom.h"
#include "util.h"

static void bloom_hashes(cr_slice key, uint64_t *h1, uint64_t *h2) {
    *h1 = cr_fnv1a64(key.data, key.len);
    *h2 = (*h1 >> 33) | 1ULL;
}

void cr_bloom_init(cr_bloom *b, uint8_t *bits, size_t nbits, unsigned k) {
    b->bits = bits; b->nbits = nbits; b->k = k ? k : 1;
    for (size_t i = 0; i < (nbits + 7) / 8; i++) bits[i] = 0;
}

void cr_bloom_add(cr_bloom *b, cr_slice key) {
    uint64_t h1, h2;
    bloom_hashes(key, &h1, &h2);
    for (unsigned i = 0; i < b->k; i++) {
        size_t pos = (size_t)((h1 + i * h2) % b->nbits);
        b->bits[pos >> 3] |= (uint8_t)(1u << (pos & 7));
    }
}

int cr_bloom_maybe(cr_bloom *b, cr_slice key) {
    uint64_t h1, h2;
    bloom_hashes(key, &h1, &h2);
    for (unsigned i = 0; i < b->k; i++) {
        size_t pos = (size_t)((h1 + i * h2) % b->nbits);
        if (!(b->bits[pos >> 3] & (1u << (pos & 7)))) return 0;
    }
    return 1;
}
