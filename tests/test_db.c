#include "test.h"
#include "crazy.h"
#include "cr_sstable.h"
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static void remove_db(const char *dir) {
    char p[1024];
    for (uint64_t i = 1; i < 100; i++) {
        snprintf(p, sizeof(p), "%s/%llu.sst", dir, (unsigned long long)i);
        unlink(p);
    }
    snprintf(p, sizeof(p), "%s/wal.log", dir);
    unlink(p);
    rmdir(dir);
}

int test_db(void) {
    const char *dir = "/tmp/crazy_db_test";
    remove_db(dir);
    cr_options opt;
    cr_options_defaults(&opt);
    opt.path = dir;
    opt.memtable_limit = 512;
    cr_db *db = cr_db_open_opts(&opt);
    CHECK(db != NULL);
    CHECK_EQ(cr_db_put(db, cr_slice_cstr("alpha"), cr_slice_cstr("one")), CR_OK);
    CHECK_EQ(cr_db_put(db, cr_slice_cstr("beta"), cr_slice_cstr("two")), CR_OK);
    uint8_t *out = NULL; size_t n = 0;
    CHECK_EQ(cr_db_get(db, cr_slice_cstr("alpha"), &out, &n), CR_OK);
    CHECK_EQ(n, 3);
    CHECK_EQ(memcmp(out, "one", 3), 0);
    free(out);
    CHECK_EQ(cr_db_delete(db, cr_slice_cstr("alpha")), CR_OK);
    CHECK_EQ(cr_db_get(db, cr_slice_cstr("alpha"), &out, &n), CR_NOT_FOUND);
    CHECK_EQ(cr_db_count(db), 1);
    cr_iter *it = cr_iter_new(db);
    cr_slice k, v;
    CHECK_EQ(cr_iter_next(it, &k, &v), 1);
    CHECK(cr_slice_eq(k, cr_slice_cstr("beta")));
    CHECK_EQ(cr_iter_next(it, &k, &v), 0);
    cr_iter_free(it);
    CHECK_EQ(cr_db_flush(db), CR_OK);
    CHECK_EQ(cr_db_compact(db), CR_OK);
    CHECK_EQ(cr_db_count(db), 1);
    cr_db_close(db);
    db = cr_db_open(dir);
    CHECK(db != NULL);
    CHECK_EQ(cr_db_get(db, cr_slice_cstr("beta"), &out, &n), CR_OK);
    free(out);
    CHECK_EQ(cr_db_count(db), 1);
    cr_db_close(db);
    db = cr_db_open(dir);
    CHECK(db != NULL);
    CHECK_EQ(cr_db_get(db, cr_slice_cstr("beta"), &out, &n), CR_OK);
    free(out);
    CHECK_EQ(cr_db_count(db), 1);
    cr_db_close(db);
    remove_db(dir);
    return 0;
}
