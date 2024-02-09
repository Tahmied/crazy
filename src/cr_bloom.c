#include "cr_bloom.h"
#include "util.h"

static void bloom_hashes(cr_slice key, uint64_t *h1, uint64_t *h2) {
    /* FNV-1a's avalanche is weak for short keys; mix the tail once. */
    uint64_t h = cr_fnv1a64(key.data, key.len);
    h ^= h >> 27;
    h *= 0x94D049BB133111EBULL;
    *h1 = h;
    *h2 = ((h >> 33) | 1ULL) * 0x9E3779B97F4A7C15ULL;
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
