#include "cr_vector.h"
#include <stdlib.h>
#include <string.h>

void cr_vec_init(cr_vector *v, size_t elem) {
    v->data = NULL; v->len = 0; v->cap = 0; v->elem = elem ? elem : 1;
}
void cr_vec_free(cr_vector *v) {
    free(v->data); v->data = NULL; v->len = 0; v->cap = 0;
}
void cr_vec_clear(cr_vector *v) { v->len = 0; }
void *cr_vec_push(cr_vector *v, const void *item) {
    if (v->len == v->cap) {
        size_t nc = v->cap ? v->cap * 2 : 8;
        unsigned char *p = (unsigned char *)realloc(v->data, nc * v->elem);
        if (!p) return NULL;
        v->data = p; v->cap = nc;
    }
    unsigned char *dst = v->data + v->len * v->elem;
    if (item) memcpy(dst, item, v->elem); else memset(dst, 0, v->elem);
    v->len++;
    return dst;
}
void *cr_vec_at(const cr_vector *v, size_t i) {
    return i < v->len ? v->data + i * v->elem : NULL;
}
void cr_vec_sort(cr_vector *v, int (*cmp)(const void *, const void *)) {
    if (v->len > 1) qsort(v->data, v->len, v->elem, cmp);
}
