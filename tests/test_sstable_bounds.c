#include "test.h"
#include "cr_sstable.h"
#include <stdlib.h>
#include <unistd.h>

int test_sstable_bounds(void) {
    const char *path = "/tmp/crazy_bounds.sst";
    cr_sst_entry e[3];
    e[0].key = cr_slice_cstr("a"); e[0].value = cr_slice_cstr("1"); e[0].deleted = 0;
    e[1].key = cr_slice_cstr("b"); e[1].value = cr_slice_cstr("2"); e[1].deleted = 0;
    e[2].key = cr_slice_cstr("c"); e[2].value = cr_slice_cstr("3"); e[2].deleted = 0;
    CHECK_EQ(cr_sst_write(path, e, 3, 10), 0);
    cr_sstable *t = cr_sst_open(path);
    CHECK(t != NULL);
    cr_slice v; int del = 0;
    CHECK_EQ(cr_sst_find(t, cr_slice_cstr("a"), &v, &del), CR_OK);
    CHECK_EQ(v.data[0], '1');
    CHECK_EQ(cr_sst_find(t, cr_slice_cstr("c"), &v, &del), CR_OK);
    CHECK_EQ(v.data[0], '3');
    CHECK_EQ(cr_sst_find(t, cr_slice_cstr("aa"), &v, &del), CR_NOT_FOUND);
    CHECK_EQ(cr_sst_find(t, cr_slice_cstr("d"), &v, &del), CR_NOT_FOUND);
    cr_sst_close(t);
    unlink(path);
    return 0;
}
