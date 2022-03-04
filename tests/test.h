#ifndef CR_TEST_H
#define CR_TEST_H
#include <stdio.h>

extern int cr_test_failures;

#define CHECK(cond) do {                                                   \
    if (!(cond)) {                                                         \
        fprintf(stderr, "  FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);  \
        cr_test_failures++;                                                \
        return 1;                                                          \
    }                                                                      \
} while (0)

#define CHECK_EQ(a, b) CHECK((a) == (b))

#define RUN(fn) do {                                                       \
    int rc_ = (fn)();                                                      \
    printf("  %-30s %s\n", #fn, rc_ ? "FAIL" : "ok");                      \
} while (0)

#endif
