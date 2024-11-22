#include "test.h"
#include "cr_sstable.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int test_corrupt(void) {
    const char *path = "/tmp/crazy_corrupt.sst";
    cr_sst_entry e;
    e.key = cr_slice_cstr("key");
    e.value = cr_slice_cstr("value");
    e.deleted = 0;
    CHECK_EQ(cr_sst_write(path, &e, 1, 10), 0);
    FILE *f = fopen(path, "r+b");
    CHECK(f != NULL);
    CHECK_EQ(fseek(f, 60, SEEK_SET), 0);
    fputc('X', f);
    fclose(f);
    cr_sstable *t = cr_sst_open(path);
    CHECK(t == NULL);
    unlink(path);
    return 0;
}
