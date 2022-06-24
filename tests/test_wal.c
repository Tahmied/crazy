#include "test.h"
#include "cr_wal.h"
#include "util.h"
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int test_wal(void) {
    const char *path = "/tmp/crazy_test_wal.log";
    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    CHECK(fd >= 0);
    CHECK_EQ(cr_wal_append(fd, cr_slice_cstr("k1"), cr_slice_cstr("v1"), 0), 0);
    CHECK_EQ(cr_wal_append(fd, cr_slice_cstr("k2"), cr_slice_cstr("v2"), 0), 0);
    CHECK_EQ(cr_wal_append(fd, cr_slice_cstr("k1"), cr_slice_empty(), 1), 0);
    fsync(fd); close(fd);
    cr_wal_log log;
    CHECK_EQ(cr_wal_replay(path, &log), 0);
    CHECK_EQ(log.n, 3);
    CHECK_EQ(log.items[0].klen, 2);
    CHECK_EQ(log.items[2].deleted, 1);
    CHECK_EQ(memcmp(log.items[1].val, "v2", 2), 0);
    cr_wal_log_free(&log);
    CHECK_EQ(cr_wal_truncate(path), 0);
    CHECK_EQ(cr_wal_replay(path, &log), 0);
    CHECK_EQ(log.n, 0);
    unlink(path);
    return 0;
}
