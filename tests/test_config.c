#include "test.h"
#include "cr_config.h"
#include <stdlib.h>
#include <unistd.h>

int test_config(void) {
    const char *path = "/tmp/crazy_test.conf";
    FILE *f = fopen(path, "w");
    CHECK(f != NULL);
    fputs("# demo\nmemtable_limit=4096\n  sync_wal = 0 \nbloom_bits_per_key=7\nflag=yes\n", f);
    fclose(f);
    cr_config cfg;
    CHECK_EQ(cr_config_load(path, &cfg), 0);
    CHECK_EQ(cr_config_get_int(&cfg, "memtable_limit", 0), 4096);
    CHECK_EQ(cr_config_get_int(&cfg, "sync_wal", 1), 0);
    CHECK_EQ(cr_config_get_bool(&cfg, "sync_wal", 1), 0);
    CHECK_EQ(cr_config_get_bool(&cfg, "flag", 0), 1);
    CHECK_EQ(cr_config_get_int(&cfg, "bloom_bits_per_key", 0), 7);
    CHECK_EQ(cr_config_get_int(&cfg, "missing", 42), 42);
    CHECK(cr_config_get(&cfg, "memtable_limit") != NULL);
    cr_config_free(&cfg);
    unlink(path);
    return 0;
}
