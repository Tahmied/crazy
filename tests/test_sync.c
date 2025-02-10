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

int test_sync(void) {
    const char *dir = "/tmp/crazy_sync_test";
    clean(dir);
    cr_db *db = cr_db_open(dir);
    CHECK(db != NULL);
    CHECK_EQ(cr_db_put(db, cr_slice_cstr("k"), cr_slice_cstr("v")), CR_OK);
    CHECK_EQ(cr_db_sync(db), CR_OK);
    uint8_t *out = NULL;
    size_t n = 0;
    cr_db_close(db);
    db = cr_db_open(dir);
    CHECK_EQ(cr_db_get(db, cr_slice_cstr("k"), &out, &n), CR_OK);
    CHECK_EQ(n, 1);
    CHECK_EQ(out[0], 'v');
    free(out);
    cr_db_close(db);
    clean(dir);
    return 0;
}
