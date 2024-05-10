#include "test.h"
#include "crazy.h"
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static void clean(const char *dir) {
    char p[1024];
    for (uint64_t i = 1; i < 50; i++) {
        snprintf(p, sizeof(p), "%s/%llu.sst", dir, (unsigned long long)i);
        unlink(p);
    }
    snprintf(p, sizeof(p), "%s/wal.log", dir);
    unlink(p);
    rmdir(dir);
}

int test_prefix(void) {
    const char *dir = "/tmp/crazy_prefix_test";
    clean(dir);
    cr_db *db = cr_db_open(dir);
    CHECK(db != NULL);
    CHECK_EQ(cr_db_put(db, cr_slice_cstr("user:3"), cr_slice_cstr("c")), CR_OK);
    CHECK_EQ(cr_db_put(db, cr_slice_cstr("user:1"), cr_slice_cstr("a")), CR_OK);
    CHECK_EQ(cr_db_put(db, cr_slice_cstr("user:2"), cr_slice_cstr("b")), CR_OK);
    CHECK_EQ(cr_db_put(db, cr_slice_cstr("cfg:x"), cr_slice_cstr("x")), CR_OK);
    cr_iter *it = cr_iter_prefix(db, cr_slice_cstr("user:"));
    cr_slice k, v;
    CHECK_EQ(cr_iter_next(it, &k, &v), 1);
    CHECK(cr_slice_eq(k, cr_slice_cstr("user:1")));
    CHECK_EQ(cr_iter_next(it, &k, &v), 1);
    CHECK(cr_slice_eq(k, cr_slice_cstr("user:2")));
    CHECK_EQ(cr_iter_next(it, &k, &v), 1);
    CHECK(cr_slice_eq(k, cr_slice_cstr("user:3")));
    CHECK_EQ(cr_iter_next(it, &k, &v), 0);
    cr_iter_free(it);
    cr_db_close(db);
    clean(dir);
    return 0;
}
