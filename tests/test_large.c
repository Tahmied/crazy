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

int test_large(void) {
    const char *dir = "/tmp/crazy_large_test";
    clean(dir);
    cr_db *db = cr_db_open(dir);
    CHECK(db != NULL);
    size_t n = 70 * 1024;
    uint8_t *big = (uint8_t *)malloc(n);
    CHECK(big != NULL);
    memset(big, 0x5A, n);
    CHECK_EQ(cr_db_put(db, cr_slice_cstr("big"), cr_slice_make(big, n)), CR_OK);
    CHECK_EQ(cr_db_flush(db), CR_OK);
    uint8_t *out = NULL; size_t got = 0;
    CHECK_EQ(cr_db_get(db, cr_slice_cstr("big"), &out, &got), CR_OK);
    CHECK_EQ(got, n);
    CHECK_EQ(memcmp(out, big, n), 0);
    free(out); free(big);
    cr_db_close(db);
    clean(dir);
    return 0;
}
