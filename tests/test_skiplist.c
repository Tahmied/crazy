#include "test.h"
#include "cr_skiplist.h"
#include <stdlib.h>

int test_skiplist(void) {
    cr_skiplist *sl = cr_sl_new();
    CHECK(sl != NULL);
    CHECK_EQ(cr_sl_put(sl, cr_slice_cstr("b"), cr_slice_cstr("2"), 0), CR_OK);
    CHECK_EQ(cr_sl_put(sl, cr_slice_cstr("a"), cr_slice_cstr("1"), 0), CR_OK);
    CHECK_EQ(cr_sl_put(sl, cr_slice_cstr("c"), cr_slice_cstr("3"), 0), CR_OK);
    for (int i = 0; i < 256; i++) {
        char key[32], val[32];
        snprintf(key, sizeof(key), "key-%03d", i);
        snprintf(val, sizeof(val), "%d", i);
        CHECK_EQ(cr_sl_put(sl, cr_slice_cstr(key), cr_slice_cstr(val), 0), CR_OK);
    }
    CHECK_EQ(cr_sl_count(sl), 259);
    cr_slice v;
    CHECK_EQ(cr_sl_get(sl, cr_slice_cstr("key-127"), &v, NULL), CR_OK);
    CHECK_EQ(v.data[0], '1');
    CHECK_EQ(cr_sl_put(sl, cr_slice_cstr("a"), cr_slice_cstr("X"), 1), CR_OK);
    int deleted = 0;
    CHECK_EQ(cr_sl_get(sl, cr_slice_cstr("a"), &v, &deleted), CR_OK);
    CHECK_EQ(deleted, 1);
    cr_kv *arr = NULL; size_t n = 0;
    cr_sl_to_array(sl, &arr, &n);
    CHECK_EQ(n, 259);
    CHECK(cr_slice_eq(cr_slice_cstr("a"), arr[0].key));
    CHECK(cr_slice_eq(cr_slice_cstr("key-000"), arr[3].key));
    free(arr);
    cr_sl_free(sl);
    return 0;
}
