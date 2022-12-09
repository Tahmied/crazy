#include "test.h"
#include "cr_skiplist.h"
#include <stdlib.h>

int test_sl_snapshot(void) {
    cr_skiplist *sl = cr_sl_new();
    CHECK(sl != NULL);
    for (int i = 99; i >= 0; i--) {
        char key[16], val[16];
        snprintf(key, sizeof(key), "%02d", i);
        snprintf(val, sizeof(val), "%d", i);
        CHECK_EQ(cr_sl_put(sl, cr_slice_cstr(key), cr_slice_cstr(val), 0), CR_OK);
    }
    cr_kv *arr = NULL; size_t n = 0;
    cr_sl_to_array(sl, &arr, &n);
    CHECK_EQ(n, 100);
    for (size_t i = 0; i < n; i++) {
        char key[16];
        snprintf(key, sizeof(key), "%02zu", i);
        CHECK(cr_slice_eq(cr_slice_cstr(key), arr[i].key));
    }
    free(arr);
    cr_sl_free(sl);
    return 0;
}
