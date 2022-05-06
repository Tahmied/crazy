#ifndef CR_SKIPLIST_H
#define CR_SKIPLIST_H
#include "crazy.h"
#include <stddef.h>
#include <stdint.h>

#define CR_SL_MAX_LEVEL 16

typedef struct { cr_slice key, value; int deleted; } cr_kv;

typedef struct cr_sl_node {
    cr_kv kv;
    int level;
    struct cr_sl_node *fwd[];
} cr_sl_node;

typedef struct {
    cr_sl_node *head;
    int level;
    uint32_t seed;
    size_t count;
} cr_skiplist;

cr_skiplist *cr_sl_new(void);
void cr_sl_free(cr_skiplist *sl);
cr_status cr_sl_put(cr_skiplist *sl, cr_slice key, cr_slice value, int deleted);
cr_status cr_sl_get(cr_skiplist *sl, cr_slice key, cr_slice *value, int *deleted);
size_t cr_sl_count(const cr_skiplist *sl);
void cr_sl_to_array(const cr_skiplist *sl, cr_kv **out, size_t *n);
#endif
