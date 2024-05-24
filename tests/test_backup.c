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

int test_backup(void) {
    const char *src = "/tmp/crazy_backup_src";
    const char *dst = "/tmp/crazy_backup_dst";
    clean(src); clean(dst);
    cr_db *db = cr_db_open(src);
    CHECK(db != NULL);
    CHECK_EQ(cr_db_put(db, cr_slice_cstr("x"), cr_slice_cstr("42")), CR_OK);
    CHECK_EQ(cr_db_flush(db), CR_OK);
    CHECK_EQ(cr_db_backup(db, dst), CR_OK);
    cr_db_close(db);
    cr_db *restored = cr_db_open(dst);
    CHECK(restored != NULL);
    uint8_t *out = NULL; size_t n = 0;
    CHECK_EQ(cr_db_get(restored, cr_slice_cstr("x"), &out, &n), CR_OK);
    CHECK_EQ(n, 2);
    CHECK_EQ(memcmp(out, "42", 2), 0);
    free(out);
    cr_db_close(restored);
    clean(src); clean(dst);
    return 0;
}
