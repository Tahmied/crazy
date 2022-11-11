#include "test.h"
#include "cr_hashmap.h"
#include <stdlib.h>

int test_hashmap_stress(void) {
    cr_hashmap *m = cr_map_new(16);
    CHECK(m != NULL);
    char key[32], val[32];
    for (int cycle = 0; cycle < 5; cycle++) {
        for (int i = 0; i < 400; i++) {
            snprintf(key, sizeof(key), "k%d", i);
            snprintf(val, sizeof(val), "v%d", i);
            CHECK_EQ(cr_map_put(m, cr_slice_cstr(key), cr_slice_cstr(val)), CR_OK);
        }
        for (int i = 0; i < 400; i += 2) {
            snprintf(key, sizeof(key), "k%d", i);
            CHECK_EQ(cr_map_del(m, cr_slice_cstr(key)), CR_OK);
        }
        CHECK_EQ(cr_map_count(m), 200);
    }
    cr_slice out;
    CHECK_EQ(cr_map_get(m, cr_slice_cstr("k399"), &out), CR_OK);
    CHECK_EQ(out.data[0], 'v');
    cr_map_free(m);
    return 0;
}
