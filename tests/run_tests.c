#include "test.h"

int cr_test_failures = 0;

int test_crc32(void);
int test_vector(void);
#include "crazy.h"

int main(void) {
    printf("crazy test suite (v%s)\n", CRZY_VERSION);
    RUN(test_crc32);
    RUN(test_slice_basic);
    RUN(test_vector);
    printf("%d failure(s)\n", cr_test_failures);
    return cr_test_failures ? 1 : 0;
}
