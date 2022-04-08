#include "test.h"
#include "cr_hashmap.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

int test_hashmap(void) {
    cr_hashmap *m = cr_map_new(32);
    CHECK(m != NULL);
    CHECK_EQ(cr_map_count(m), 0);
    CHECK_EQ(cr_map_put(m, cr_slice_cstr("alpha"), cr_slice_cstr("one")), CR_OK);
    CHECK_EQ(cr_map_put(m, cr_slice_cstr("beta"), cr_slice_cstr("two")), CR_OK);
    cr_slice v;
    CHECK_EQ(cr_map_get(m, cr_slice_cstr("alpha"), &v), CR_OK);
    CHECK_EQ(v.len, 3);
    CHECK_EQ(memcmp(v.data, "one", 3), 0);
    CHECK_EQ(cr_map_put(m, cr_slice_cstr("alpha"), cr_slice_cstr("uno")), CR_OK);
    CHECK_EQ(cr_map_get(m, cr_slice_cstr("alpha"), &v), CR_OK);
    CHECK_EQ(v.data[2], 'o');
    for (int i = 0; i < 200; i++) {
        char key[32], val[32];
        snprintf(key, sizeof(key), "k%d", i);
        snprintf(val, sizeof(val), "v%d", i);
        CHECK_EQ(cr_map_put(m, cr_slice_cstr(key), cr_slice_cstr(val)), CR_OK);
    }
    CHECK_EQ(cr_map_count(m), 202);
    CHECK_EQ(cr_map_del(m, cr_slice_cstr("beta")), CR_OK);
    CHECK_EQ(cr_map_get(m, cr_slice_cstr("beta"), &v), CR_NOT_FOUND);
    CHECK_EQ(cr_map_count(m), 201);
    cr_map_free(m);
    return 0;
}
