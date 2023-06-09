#include "crazy.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static double now_s(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

int main(void) {
    const char *dir = "/tmp/crazy_bench";
    cr_options opt;
    cr_options_defaults(&opt);
    opt.path = dir;
    opt.memtable_limit = 16 * 1024;
    cr_db *db = cr_db_open_opts(&opt);
    if (!db) { fprintf(stderr, "cannot open benchmark database\n"); return 1; }
    const int n = 20000;
    char key[32], val[32];
    double t0 = now_s();
    for (int i = 0; i < n; i++) {
        snprintf(key, sizeof(key), "key:%06d", i);
        snprintf(val, sizeof(val), "value:%d", i);
        if (cr_db_put(db, cr_slice_cstr(key), cr_slice_cstr(val)) != CR_OK) return 1;
    }
    double t1 = now_s();
    for (int i = 0; i < n; i++) {
        uint8_t *out = NULL; size_t len = 0;
        snprintf(key, sizeof(key), "key:%06d", i);
        if (cr_db_get(db, cr_slice_cstr(key), &out, &len) != CR_OK) return 1;
        free(out);
    }
    double t2 = now_s();
    printf("puts: %d in %.3fs (%.0f ops/s)\n", n, t1 - t0, n / (t1 - t0));
    printf("gets: %d in %.3fs (%.0f ops/s)\n", n, t2 - t1, n / (t2 - t1));
    printf("live keys: %zu\n", cr_db_count(db));
    cr_db_close(db);
    return 0;
}
