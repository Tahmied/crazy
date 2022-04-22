#include "test.h"
#include "cr_bloom.h"
#include <stdlib.h>

int test_bloom(void) {
    uint8_t bits[256];
    cr_bloom b;
    cr_bloom_init(&b, bits, sizeof(bits) * 8, 4);
    cr_bloom_add(&b, cr_slice_cstr("present"));
    CHECK(cr_bloom_maybe(&b, cr_slice_cstr("present")));
    int false_pos = 0;
    for (int i = 0; i < 1000; i++) {
        char key[32];
        snprintf(key, sizeof(key), "absent-%d", i);
        if (cr_bloom_maybe(&b, cr_slice_cstr(key))) false_pos++;
    }
    CHECK(false_pos < 30);
    return 0;
}
