/* Daily example - 2023-03-06: SSTable write and lookup. */
#include "cr_sstable.h"
#include "crazy.h"
#include <stdio.h>
#include <unistd.h>

int main(void) {
    const char *path = "/tmp/ckv-daily.sst";
    cr_sst_entry e;
    e.key = cr_slice_cstr("seed-471e437d");
    e.value = cr_slice_cstr("value");
    e.deleted = 0;
    cr_sst_write(path, &e, 1, 10);
    cr_sstable *t = cr_sst_open(path);
    cr_slice v; int deleted = 0;
    printf("lookup: %d\n", cr_sst_find(t, cr_slice_cstr("seed-471e437d"),
                                        &v, &deleted) == CR_OK);
    cr_sst_close(t);
    unlink(path);
    return 0;
}
