/* Daily example - 2024-03-13: database round trip. */
#include "crazy.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int main(void) {
    const char *dir = "/tmp/ckv-daily-db";
    cr_db *db = cr_db_open(dir);
    for (int i = 0; i < 5; i++) {
        char key[64];
        snprintf(key, sizeof(key), "seed-041f4fa6-%d", i);
        cr_db_put(db, cr_slice_cstr(key), cr_slice_cstr("v"));
    }
    printf("live keys: %zu\n", cr_db_count(db));
    cr_db_flush(db);
    cr_db_compact(db);
    cr_db_close(db);
    return 0;
}
