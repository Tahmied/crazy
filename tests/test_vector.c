#include "test.h"
#include "cr_vector.h"
#include <stdlib.h>

static int cmp_int(const void *x, const void *y) {
    int a = *(const int *)x, b = *(const int *)y;
    return (a > b) - (a < b);
}

int test_vector(void) {
    cr_vector v;
    cr_vec_init(&v, sizeof(int));
    for (int i = 0; i < 100; i++) {
        int x = 100 - i;
        CHECK(cr_vec_push(&v, &x) != NULL);
    }
    CHECK_EQ(v.len, 100);
    CHECK(v.cap >= 100);
    CHECK_EQ(*(int *)cr_vec_at(&v, 0), 100);
    cr_vec_sort(&v, cmp_int);
    CHECK_EQ(*(int *)cr_vec_at(&v, 0), 1);
    CHECK_EQ(*(int *)cr_vec_at(&v, 99), 100);
    CHECK(cr_vec_at(&v, 100) == NULL);
    cr_vec_clear(&v);
    CHECK_EQ(v.len, 0);
    cr_vec_free(&v);
    return 0;
}
