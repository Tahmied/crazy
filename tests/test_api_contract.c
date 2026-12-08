#include "test.h"
#include "crazy.h"
#include "cr_sstable.h"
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

int test_api_contract(void) {
    cr_options opt;
    cr_options_defaults(&opt);
    CHECK_EQ(opt.memtable_limit, 64 * 1024);
    CHECK_EQ(opt.sync_wal, 1);
    CHECK_EQ(opt.bloom_bits_per_key, 10);

    /* All public entry points must reject NULL handles safely. */
    CHECK_EQ(cr_db_put(NULL, cr_slice_cstr("k"), cr_slice_cstr("v")), CR_INVALID);
    CHECK_EQ(cr_db_delete(NULL, cr_slice_cstr("k")), CR_INVALID);
    uint8_t *out = NULL;
    size_t len = 0;
    CHECK_EQ(cr_db_get(NULL, cr_slice_cstr("k"), &out, &len), CR_INVALID);
    CHECK_EQ(cr_db_compact(NULL), CR_INVALID);
    CHECK_EQ(cr_db_count(NULL), 0);
    CHECK_EQ(cr_db_estimate_size(NULL), 0);
    CHECK(cr_iter_new(NULL) == NULL);
    CHECK(cr_iter_prefix(NULL, cr_slice_cstr("p")) == NULL);

    const char *dir = "/tmp/crazy_contract_test";
    cleanup_db(dir);
    cr_db *db = cr_db_open(dir);
    CHECK(db != NULL);
    CHECK(strcmp(cr_db_last_error(db), "") == 0);

    CHECK_EQ(cr_db_put(db, cr_slice_empty(), cr_slice_cstr("v")), CR_INVALID);
    char big[300000];
    memset(big, 'x', sizeof(big));
    CHECK_EQ(cr_db_put(db, cr_slice_make(big, sizeof(big)), cr_slice_cstr("v")),
             CR_INVALID);

    CHECK_EQ(cr_db_get(db, cr_slice_cstr("missing"), &out, &len), CR_NOT_FOUND);
    CHECK(out == NULL);
    CHECK_EQ(len, 0);

    CHECK_EQ(cr_db_put(db, cr_slice_cstr("ok"), cr_slice_cstr("yes")), CR_OK);
    CHECK_EQ(cr_db_get(db, cr_slice_cstr("ok"), &out, &len), CR_OK);
    CHECK_EQ(len, 3);
    CHECK_EQ(memcmp(out, "yes", 3), 0);
    free(out);

    CHECK(cr_sst_open("/tmp/crazy-no-such-table.sst") == NULL);
    cr_db_close(db);
    cleanup_db(dir);
    return 0;
}
