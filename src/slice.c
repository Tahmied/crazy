#include "crazy.h"
#include <string.h>

cr_slice cr_slice_make(const void *data, size_t len) {
    cr_slice s;
    s.data = (const uint8_t *)data;
    s.len = len;
    return s;
}

cr_slice cr_slice_empty(void) {
    return cr_slice_make(NULL, 0);
}

cr_slice cr_slice_cstr(const char *s) {
    return cr_slice_make(s, strlen(s));
}

int cr_slice_cmp(cr_slice a, cr_slice b) {
    size_t n = a.len < b.len ? a.len : b.len;
    if (n && memcmp(a.data, b.data, n) != 0)
        return memcmp(a.data, b.data, n) < 0 ? -1 : 1;
    if (a.len == b.len) return 0;
    return a.len < b.len ? -1 : 1;
}

int cr_slice_eq(cr_slice a, cr_slice b) {
    return cr_slice_cmp(a, b) == 0;
}
