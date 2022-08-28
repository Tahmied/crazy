/* Daily example - 2022-08-28: WAL append and replay. */
#include "cr_wal.h"
#include "crazy.h"
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

int main(void) {
    const char *path = "/tmp/ckv-daily-wal.log";
    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    for (int i = 0; i < 8; i++) {
        char key[64];
        snprintf(key, sizeof(key), "seed-d6d4bab8-%d", i);
        cr_wal_append(fd, cr_slice_cstr(key), cr_slice_cstr("v"), 0);
    }
    close(fd);
    cr_wal_log log;
    cr_wal_replay(path, &log);
    printf("records replayed: %zu\n", log.n);
    cr_wal_log_free(&log);
    unlink(path);
    return 0;
}
