#include "test.h"
#include "util.h"
#include <string.h>

int test_crc32(void) {
    CHECK_EQ(cr_crc32((const uint8_t *)"123456789", 9), 0xCBF43926u);
    CHECK_EQ(cr_crc32((const uint8_t *)"", 0), 0u);
    CHECK(cr_fnv1a64((const uint8_t *)"a", 1) !=
           cr_fnv1a64((const uint8_t *)"b", 1));
    uint8_t four[4] = {0x78, 0x56, 0x34, 0x12};
    CHECK_EQ(cr_le32(four), 0x12345678u);
    uint8_t out[4];
    cr_put_le32(out, 0x12345678u);
    CHECK_EQ(memcmp(out, four, 4), 0);
    return 0;
}
