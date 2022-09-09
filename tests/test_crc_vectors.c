#include "test.h"
#include "util.h"

int test_crc_vectors(void) {
    CHECK_EQ(cr_crc32((const uint8_t *)"a", 1), 0xE8B7BE43u);
    CHECK_EQ(cr_crc32((const uint8_t *)"abc", 3), 0x352441C2u);
    CHECK_EQ(cr_crc32((const uint8_t *)"hello world", 11), 0x0D4A1185u);
    return 0;
}
