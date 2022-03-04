#include "test.h"
#include "crazy.h"
int test_slice_basic(void) {
    cr_slice a = cr_slice_cstr("apple"), b = cr_slice_cstr("apple");
    CHECK(cr_slice_eq(a, b));
    CHECK(cr_slice_cmp(cr_slice_cstr("a"), cr_slice_cstr("b")) < 0);
    CHECK(cr_slice_cmp(cr_slice_cstr("aa"), cr_slice_cstr("a")) > 0);
    return 0;
}
