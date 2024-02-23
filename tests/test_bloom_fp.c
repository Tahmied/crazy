#include "test.h"
#include "cr_bloom.h"
#include <stdlib.h>

int test_bloom_fp(void) {
    size_t bits = 1 << 17;
    uint8_t *store = (uint8_t *)calloc(bits / 8, 1);
    CHECK(store != NULL);
    cr_bloom b;
    cr_bloom_init(&b, store, bits, 5);
    char key[32];
    for (int i = 0; i < 5000; i++) {
        snprintf(key, sizeof(key), "present-%d", i);
        cr_bloom_add(&b, cr_slice_cstr(key));
        CHECK(cr_bloom_maybe(&b, cr_slice_cstr(key)));
    }
    int fp = 0;
    for (int i = 0; i < 20000; i++) {
        snprintf(key, sizeof(key), "absent-%d", i);
        if (cr_bloom_maybe(&b, cr_slice_cstr(key))) fp++;
    }
    CHECK(fp < 200);
    free(store);
    return 0;
}
