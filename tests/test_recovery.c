#include "test.h"
#include "crazy.h"
#include "cr_wal.h"
#include "util.h"
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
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

/* Simulate a crash between WAL append and memtable flush by writing the log
   directly, then verifying that a fresh handle replays it. */
int test_recovery(void) {
    const char *dir = "/tmp/crazy_recovery_test";
    cleanup_db(dir);
    CHECK_EQ(mkdir(dir, 0755), 0);
    char wal[1024];
    snprintf(wal, sizeof(wal), "%s/wal.log", dir);
    int fd = open(wal, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    CHECK(fd >= 0);
    CHECK_EQ(cr_wal_append(fd, cr_slice_cstr("alpha"), cr_slice_cstr("one"), 0), 0);
    CHECK_EQ(cr_wal_append(fd, cr_slice_cstr("beta"), cr_slice_cstr("two"), 0), 0);
    CHECK_EQ(cr_wal_append(fd, cr_slice_cstr("alpha"), cr_slice_empty(), 1), 0);
    close(fd);

    cr_db *db = cr_db_open(dir);
    CHECK(db != NULL);
    CHECK_EQ(cr_db_count(db), 1);
    uint8_t *out = NULL;
    size_t n = 0;
    CHECK_EQ(cr_db_get(db, cr_slice_cstr("beta"), &out, &n), CR_OK);
    CHECK_EQ(n, 3);
    CHECK_EQ(memcmp(out, "two", 3), 0);
    free(out);
    CHECK_EQ(cr_db_get(db, cr_slice_cstr("alpha"), &out, &n), CR_NOT_FOUND);
    cr_db_close(db);

    /* Append a record with a deliberately wrong CRC; replay must discard it. */
    fd = open(wal, O_WRONLY | O_APPEND, 0644);
    CHECK(fd >= 0);
    uint8_t hdr[16];
    cr_put_le32(hdr, 0x5245434Bu);
    cr_put_le32(hdr + 4, 1);
    cr_put_le32(hdr + 8, 1);
    cr_put_le32(hdr + 12, 0);
    CHECK_EQ(cr_write_all(fd, hdr, sizeof(hdr)), 0);
    CHECK_EQ(cr_write_all(fd, "k", 1), 0);
    CHECK_EQ(cr_write_all(fd, "v", 1), 0);
    close(fd);

    struct stat st;
    CHECK_EQ(stat(wal, &st), 0);
    off_t before = st.st_size;
    db = cr_db_open(dir);
    CHECK(db != NULL);
    CHECK_EQ(cr_db_count(db), 1);
    cr_db_close(db);
    CHECK_EQ(stat(wal, &st), 0);
    CHECK(st.st_size < before);

    cleanup_db(dir);
    return 0;
}
