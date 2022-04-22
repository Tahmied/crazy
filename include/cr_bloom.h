#ifndef CR_BLOOM_H
#define CR_BLOOM_H
#include "crazy.h"
#include <stddef.h>
typedef struct {
    uint8_t *bits;
    size_t nbits;
    unsigned k;
} cr_bloom;
void cr_bloom_init(cr_bloom *b, uint8_t *bits, size_t nbits, unsigned k);
void cr_bloom_add(cr_bloom *b, cr_slice key);
int  cr_bloom_maybe(cr_bloom *b, cr_slice key);
#endif
