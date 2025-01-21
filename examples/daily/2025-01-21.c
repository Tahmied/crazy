/* Daily example - 2025-01-21: Bloom membership. */
#include "cr_bloom.h"
#include "crazy.h"
#include <stdio.h>

int main(void) {
    uint8_t bits[256];
    cr_bloom b;
    cr_bloom_init(&b, bits, sizeof(bits) * 8, 4);
    cr_bloom_add(&b, cr_slice_cstr("seed-81886c1c"));
    printf("seed-81886c1c present: %d\n",
           cr_bloom_maybe(&b, cr_slice_cstr("seed-81886c1c")));
    printf("seed-81886c1c-absent present: %d\n",
           cr_bloom_maybe(&b, cr_slice_cstr("seed-81886c1c-absent")));
    return 0;
}
