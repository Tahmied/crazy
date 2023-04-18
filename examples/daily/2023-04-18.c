/* Daily example - 2023-04-18: Bloom membership. */
#include "cr_bloom.h"
#include "crazy.h"
#include <stdio.h>

int main(void) {
    uint8_t bits[256];
    cr_bloom b;
    cr_bloom_init(&b, bits, sizeof(bits) * 8, 4);
    cr_bloom_add(&b, cr_slice_cstr("seed-ca2738e9"));
    printf("seed-ca2738e9 present: %d\n",
           cr_bloom_maybe(&b, cr_slice_cstr("seed-ca2738e9")));
    printf("seed-ca2738e9-absent present: %d\n",
           cr_bloom_maybe(&b, cr_slice_cstr("seed-ca2738e9-absent")));
    return 0;
}
