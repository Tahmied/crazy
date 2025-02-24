#include "test.h"
#include "cr_sstable.h"
#include "util.h"
#include <fcntl.h>
#include <string.h>
#include <unistd.h>

int test_header(void) {
    const char *path = "/tmp/crazy_header.sst";
    cr_sst_entry e;
    e.key = cr_slice_cstr("k"); e.value = cr_slice_cstr("v"); e.deleted = 0;
    CHECK_EQ(cr_sst_write(path, &e, 1, 10), 0);
    int fd = open(path, O_RDONLY);
    CHECK(fd >= 0);
    uint8_t hdr[12];
    CHECK_EQ(cr_read_exact(fd, hdr, 12), 0);
    CHECK_EQ(memcmp(hdr, "CRZYSST\0", 8), 0);
    CHECK_EQ(cr_le32(hdr + 8), 1u);
    close(fd);
    unlink(path);
    return 0;
}
