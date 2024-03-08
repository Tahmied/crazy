#include "test.h"
#include "crazy.h"
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static void clean(const char *dir) {
    char p[1024];
    for (uint64_t i = 1; i < 300; i++) {
        snprintf(p, sizeof(p), "%s/%llu.sst", dir, (unsigned long long)i);
        unlink(p);
    }
    snprintf(p, sizeof(p), "%s/wal.log", dir);
    unlink(p);
    rmdir(dir);
}

int test_stress(void) {
    const char *dir = "/tmp/crazy_stress_test";
    clean(dir);
    cr_options opt;
    cr_options_defaults(&opt);
    opt.path = dir;
    opt.memtable_limit = 2048;
    cr_db *db = cr_db_open_opts(&opt);
    CHECK(db != NULL);
    char key[32], val[32];
    for (int round = 0; round < 3; round++) {
        for (int i = 0; i < 600; i++) {
            snprintf(key, sizeof(key), "k%04d", i);
            snprintf(val, sizeof(val), "v%d-%d", round, i);
            CHECK_EQ(cr_db_put(db, cr_slice_cstr(key), cr_slice_cstr(val)), CR_OK);
        }
        CHECK_EQ(cr_db_flush(db), CR_OK);
    }
    CHECK_EQ(cr_db_count(db), 600);
    CHECK_EQ(cr_db_compact(db), CR_OK);
    for (int i = 0; i < 600; i++) {
        uint8_t *out = NULL; size_t n = 0;
        snprintf(key, sizeof(key), "k%04d", i);
        CHECK_EQ(cr_db_get(db, cr_slice_cstr(key), &out, &n), CR_OK);
        CHECK_EQ(n, 6);
        CHECK_EQ(out[0], 'v');
        CHECK_EQ(out[2], '2');
        free(out);
    }
    cr_db_close(db);
    clean(dir);
    return 0;
}
