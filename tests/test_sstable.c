#include "test.h"
#include "cr_sstable.h"
#include "util.h"
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int collect(void *ctx, const cr_sst_entry *e) {
    size_t *n = (size_t *)ctx;
    if (!e->deleted) (*n)++;
    return 0;
}

int test_sstable(void) {
    const char *path = "/tmp/crazy_test.sst";
    cr_sst_entry entries[3];
    entries[0].key = cr_slice_cstr("beta");  entries[0].value = cr_slice_cstr("2"); entries[0].deleted = 0;
    entries[1].key = cr_slice_cstr("alpha"); entries[1].value = cr_slice_cstr("1"); entries[1].deleted = 0;
    entries[2].key = cr_slice_cstr("gone");  entries[2].value = cr_slice_empty();   entries[2].deleted = 1;
    CHECK_EQ(cr_sst_write(path, entries, 3, 10), 0);
    cr_sstable *t = cr_sst_open(path);
    CHECK(t != NULL);
    CHECK_EQ(cr_sst_count(t), 3);
    cr_slice v; int del = 0;
    CHECK_EQ(cr_sst_find(t, cr_slice_cstr("alpha"), &v, &del), CR_OK);
    CHECK_EQ(v.data[0], '1');
    CHECK_EQ(del, 0);
    CHECK_EQ(cr_sst_find(t, cr_slice_cstr("gone"), &v, &del), CR_OK);
    CHECK_EQ(del, 1);
    CHECK_EQ(cr_sst_find(t, cr_slice_cstr("missing"), &v, &del), CR_NOT_FOUND);
    size_t live = 0;
    CHECK_EQ(cr_sst_foreach(t, &live, collect), CR_OK);
    CHECK_EQ(live, 2);
    cr_sst_close(t);
    unlink(path);
    return 0;
}
