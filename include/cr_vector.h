#ifndef CR_VECTOR_H
#define CR_VECTOR_H
#include <stddef.h>
typedef struct {
    unsigned char *data;
    size_t len, cap, elem;
} cr_vector;
void cr_vec_init(cr_vector *v, size_t elem);
void cr_vec_free(cr_vector *v);
void cr_vec_clear(cr_vector *v);
void *cr_vec_push(cr_vector *v, const void *item);
void *cr_vec_at(const cr_vector *v, size_t i);
void cr_vec_sort(cr_vector *v, int (*cmp)(const void *, const void *));
void *cr_vec_search(const cr_vector *v, const void *key, int (*cmp)(const void *, const void *));
#endif
