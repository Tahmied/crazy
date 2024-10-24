/* Daily example - 2024-10-24: Bloom membership. */
#include "cr_bloom.h"
#include "crazy.h"
#include <stdio.h>

int main(void) {
    uint8_t bits[256];
    cr_bloom b;
    cr_bloom_init(&b, bits, sizeof(bits) * 8, 4);
    cr_bloom_add(&b, cr_slice_cstr("seed-b0085c1d"));
    printf("seed-b0085c1d present: %d\n",
           cr_bloom_maybe(&b, cr_slice_cstr("seed-b0085c1d")));
    printf("seed-b0085c1d-absent present: %d\n",
           cr_bloom_maybe(&b, cr_slice_cstr("seed-b0085c1d-absent")));
    return 0;
}
