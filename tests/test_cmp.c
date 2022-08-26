#include "test.h"
#include "crazy.h"

int test_cmp(void) {
    CHECK_EQ(cr_slice_cmp(cr_slice_empty(), cr_slice_empty()), 0);
    CHECK(cr_slice_cmp(cr_slice_empty(), cr_slice_cstr("a")) < 0);
    CHECK(cr_slice_cmp(cr_slice_cstr("a"), cr_slice_empty()) > 0);
    CHECK(cr_slice_cmp(cr_slice_cstr("abc"), cr_slice_cstr("abd")) < 0);
    CHECK(cr_slice_cmp(cr_slice_cstr("abd"), cr_slice_cstr("abc")) > 0);
    CHECK(cr_slice_eq(cr_slice_cstr("x"), cr_slice_cstr("x")));
    return 0;
}
