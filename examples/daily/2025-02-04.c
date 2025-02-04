/* Daily example - 2025-02-04: container basics. */
#include "cr_vector.h"
#include "cr_hashmap.h"
#include "crazy.h"
#include <stdio.h>

int main(void) {
    cr_vector v;
    cr_vec_init(&v, sizeof(int));
    for (int i = 0; i < 7; i++) cr_vec_push(&v, &i);
    printf("vector length: %zu\n", v.len);
    cr_vec_free(&v);

    cr_hashmap *m = cr_map_new(16);
    cr_map_put(m, cr_slice_cstr("seed-3c51d142"), cr_slice_cstr("value"));
    cr_slice out;
    printf("map lookup: %d\n",
           cr_map_get(m, cr_slice_cstr("seed-3c51d142"), &out) == CR_OK);
    cr_map_free(m);
    return 0;
}
