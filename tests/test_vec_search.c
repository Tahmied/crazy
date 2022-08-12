#include "test.h"
#include "cr_vector.h"
#include <stdlib.h>

static int cmp_int(const void *x, const void *y) {
    int a = *(const int *)x, b = *(const int *)y;
    return (a > b) - (a < b);
}

int test_vec_search(void) {
    cr_vector v;
    cr_vec_init(&v, sizeof(int));
    for (int i = 0; i < 64; i++) { int x = i * 2; cr_vec_push(&v, &x); }
    cr_vec_sort(&v, cmp_int);
    int want = 42, miss = 43;
    CHECK(cr_vec_search(&v, &want, cmp_int) != NULL);
    CHECK_EQ(*(int *)cr_vec_search(&v, &want, cmp_int), 42);
    CHECK(cr_vec_search(&v, &miss, cmp_int) == NULL);
    cr_vec_free(&v);
    return 0;
}
