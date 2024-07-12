#include "test.h"
#include "util.h"

int test_rng(void) {
    uint32_t a = 12345, b = 12345;
    for (int i = 0; i < 1000; i++) CHECK_EQ(cr_xorshift32(&a), cr_xorshift32(&b));
    uint32_t c = 1;
    uint32_t first = cr_xorshift32(&c);
    CHECK(first != 0);
    CHECK(cr_xorshift32(&c) != first);
    return 0;
}
