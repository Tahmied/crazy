#include "crazy.h"
#include "cr_config.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void usage(const char *prog) {
    fprintf(stderr,
        "usage: %s [--data DIR] [--config FILE] COMMAND [args]\n"
        "commands:\n"
        "  put KEY VALUE   insert or replace a key\n"
        "  get KEY         print the value for KEY\n"
        "  del KEY         remove a key\n"
        "  list            list all live keys\n"
        "  stats           print database statistics\n"
        "  flush           flush the memtable to an SSTable\n"
        "  compact         merge SSTables into one\n"
        "  verify          check that every table opens cleanly\n"
        "  verify-range P  list keys beginning with P\n"
        "  --config FILE   load memtable_limit, sync_wal, bloom_bits_per_key\n",
        prog);
}

int main(int argc, char **argv) {
    const char *dir = "./data";
    const char *cfg_path = NULL;
    int i = 1;
    while (i < argc && argv[i][0] == '-') {
        if (strcmp(argv[i], "--data") == 0 && i + 1 < argc) { dir = argv[++i]; }
        else if (strcmp(argv[i], "--config") == 0 && i + 1 < argc) { cfg_path = argv[++i]; }
        else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            usage(argv[0]); return 0;
        } else { usage(argv[0]); return 2; }
        i++;
    }
    if (i >= argc) { usage(argv[0]); return 2; }
    const char *cmd = argv[i++];

    cr_options opt;
    cr_options_defaults(&opt);
    opt.path = dir;
    if (cfg_path) {
        cr_config cfg;
        if (cr_config_load(cfg_path, &cfg) == 0) {
            int v = cr_config_get_int(&cfg, "memtable_limit", (int)opt.memtable_limit);
            if (v > 0) opt.memtable_limit = (size_t)v;
            v = cr_config_get_int(&cfg, "sync_wal", opt.sync_wal);
            opt.sync_wal = v;
            v = cr_config_get_int(&cfg, "bloom_bits_per_key", opt.bloom_bits_per_key);
            if (v > 0) opt.bloom_bits_per_key = v;
            cr_config_free(&cfg);
        }
    }
    cr_db *db = cr_db_open_opts(&opt);
    if (!db) { fprintf(stderr, "ckv: cannot open %s\n", dir); return 1; }
    int rc = 0;

    if (strcmp(cmd, "put") == 0 && i + 1 < argc) {
        rc = cr_db_put(db, cr_slice_cstr(argv[i]), cr_slice_cstr(argv[i + 1]));
    } else if (strcmp(cmd, "get") == 0 && i < argc) {
        uint8_t *out = NULL; size_t n = 0;
        cr_status st = cr_db_get(db, cr_slice_cstr(argv[i]), &out, &n);
        if (st == CR_OK) { fwrite(out, 1, n, stdout); fputc('\n', stdout); free(out); }
        else { fprintf(stderr, "ckv: key not found\n"); rc = 1; }
    } else if (strcmp(cmd, "del") == 0 && i < argc) {
        rc = cr_db_delete(db, cr_slice_cstr(argv[i]));
    } else if (strcmp(cmd, "list") == 0) {
        cr_iter *it = cr_iter_new(db);
        cr_slice k, v;
        while (cr_iter_next(it, &k, &v)) {
            fwrite(k.data, 1, k.len, stdout);
            fputs(" = ", stdout);
            fwrite(v.data, 1, v.len, stdout);
            fputc('\n', stdout);
        }
        cr_iter_free(it);
    } else if (strcmp(cmd, "stats") == 0) {
        printf("version: %s\nlive keys: %zu\n", CRZY_VERSION, cr_db_count(db));
        printf("estimated bytes: %llu\n", (unsigned long long)cr_db_estimate_size(db));
    } else if (strcmp(cmd, "flush") == 0) {
        rc = cr_db_flush(db);
    } else if (strcmp(cmd, "compact") == 0) {
        rc = cr_db_compact(db);
    } else if (strcmp(cmd, "verify-range") == 0 && i < argc) {
        cr_iter *it = cr_iter_prefix(db, cr_slice_cstr(argv[i]));
        cr_slice k, v;
        while (cr_iter_next(it, &k, &v)) {
            fwrite(k.data, 1, k.len, stdout);
            fputs(" = ", stdout);
            fwrite(v.data, 1, v.len, stdout);
            fputc('\n', stdout);
        }
        cr_iter_free(it);
    } else if (strcmp(cmd, "verify") == 0) {
        char *report = NULL;
        rc = cr_db_verify(db, &report);
        if (report) { fputs(report, stdout); free(report); }
    } else {
        usage(argv[0]);
        rc = 2;
    }
    if (rc != 0 && rc != CR_NOT_FOUND)
        fprintf(stderr, "ckv: %s failed: %s\n", cmd, cr_db_last_error(db));
    cr_db_close(db);
    return rc < 0 ? 1 : rc;
}
