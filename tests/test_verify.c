#include "test.h"
#include "crazy.h"
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static void cleanup_db(const char *dir) {
    char path[1024];
    for (uint64_t i = 1; i < 20; i++) {
        snprintf(path, sizeof(path), "%s/%llu.sst", dir, (unsigned long long)i);
        unlink(path);
    }
    snprintf(path, sizeof(path), "%s/wal.log", dir);
    unlink(path);
    rmdir(dir);
}

int test_verify(void) {
    const char *dir = "/tmp/crazy_verify_test";
    cleanup_db(dir);
    cr_db *db = cr_db_open(dir);
    CHECK(db != NULL);
    CHECK_EQ(cr_db_put(db, cr_slice_cstr("k"), cr_slice_cstr("v")), CR_OK);
    CHECK_EQ(cr_db_flush(db), CR_OK);

    char *report = NULL;
    CHECK_EQ(cr_db_verify(db, &report), CR_OK);
    CHECK(report != NULL);
    CHECK(strstr(report, "tables: 1") != NULL);
    CHECK(strstr(report, "live keys: 1") != NULL);
    CHECK(strstr(report, "ok") != NULL);
    free(report);

    char path[1024];
    snprintf(path, sizeof(path), "%s/1.sst", dir);
    FILE *f = fopen(path, "r+b");
    CHECK(f != NULL);
    CHECK_EQ(fseek(f, 60, SEEK_SET), 0);
    fputc('X', f);
    fclose(f);

    report = NULL;
    CHECK_EQ(cr_db_verify(db, &report), CR_IO);
    CHECK(report != NULL);
    CHECK(strstr(report, "CORRUPT") != NULL);
    free(report);

    cr_db_close(db);
    cleanup_db(dir);
    return 0;
}
