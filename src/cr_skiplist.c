#include "cr_skiplist.h"
#include "util.h"
#include <stdlib.h>
#include <string.h>

static unsigned char *dup_bytes(const uint8_t *p, size_t n) {
    unsigned char *q = (unsigned char *)malloc(n ? n : 1);
    if (q && n) memcpy(q, p, n);
    return q;
}

static int random_level(cr_skiplist *sl) {
    if (sl->seed == 0) sl->seed = 0x9E3779B9u;
    int lvl = 1;
    while (lvl < CR_SL_MAX_LEVEL && (cr_xorshift32(&sl->seed) & 3u) == 0)
        lvl++;
    return lvl;
}

cr_skiplist *cr_sl_new(void) {
    cr_skiplist *sl = (cr_skiplist *)calloc(1, sizeof(*sl));
    if (!sl) return NULL;
    size_t bytes = sizeof(cr_sl_node) + CR_SL_MAX_LEVEL * sizeof(cr_sl_node *);
    sl->head = (cr_sl_node *)calloc(1, bytes);
    if (!sl->head) { free(sl); return NULL; }
    sl->head->level = CR_SL_MAX_LEVEL;
    sl->seed = 0x9E3779B9u;
    sl->level = 1;
    return sl;
}

void cr_sl_free(cr_skiplist *sl) {
    if (!sl) return;
    cr_sl_node *cur = sl->head->fwd[0];
    while (cur) {
        cr_sl_node *next = cur->fwd[0];
        free((void *)cur->kv.key.data);
        free((void *)cur->kv.value.data);
        free(cur);
        cur = next;
    }
    free(sl->head);
    free(sl);
}

cr_status cr_sl_put(cr_skiplist *sl, cr_slice key, cr_slice value, int deleted) {
    if (!sl || key.len == 0) return CR_INVALID;
    cr_sl_node *update[CR_SL_MAX_LEVEL];
    cr_sl_node *cur = sl->head;
    for (int i = sl->level - 1; i >= 0; i--) {
        while (cur->fwd[i] && cr_slice_cmp(cur->fwd[i]->kv.key, key) < 0)
            cur = cur->fwd[i];
        update[i] = cur;
    }
    if (cur->fwd[0] && cr_slice_eq(cur->fwd[0]->kv.key, key)) {
        cr_sl_node *old = cur->fwd[0];
        free((void *)old->kv.value.data);
        old->kv.value.data = dup_bytes(value.data, value.len);
        old->kv.value.len = value.len;
        old->kv.deleted = deleted;
        return CR_OK;
    }
    int lvl = random_level(sl);
    if (lvl > sl->level) {
        for (int i = sl->level; i < lvl; i++) update[i] = sl->head;
        sl->level = lvl;
    }
    size_t bytes = sizeof(cr_sl_node) + (size_t)lvl * sizeof(cr_sl_node *);
    cr_sl_node *node = (cr_sl_node *)calloc(1, bytes);
    if (!node) return CR_ERR;
    node->kv.key.data = dup_bytes(key.data, key.len);
    node->kv.key.len = key.len;
    node->kv.value.data = dup_bytes(value.data, value.len);
    node->kv.value.len = value.len;
    node->kv.deleted = deleted;
    node->level = lvl;
    for (int i = 0; i < lvl; i++) {
        node->fwd[i] = update[i]->fwd[i];
        update[i]->fwd[i] = node;
    }
    sl->count++;
    return CR_OK;
}

cr_status cr_sl_get(cr_skiplist *sl, cr_slice key, cr_slice *value, int *deleted) {
    if (!sl) return CR_INVALID;
    cr_sl_node *cur = sl->head;
    for (int i = sl->level - 1; i >= 0; i--)
        while (cur->fwd[i] && cr_slice_cmp(cur->fwd[i]->kv.key, key) < 0)
            cur = cur->fwd[i];
    cur = cur->fwd[0];
    if (!cur || !cr_slice_eq(cur->kv.key, key)) return CR_NOT_FOUND;
    if (value) *value = cur->kv.value;
    if (deleted) *deleted = cur->kv.deleted;
    return CR_OK;
}

size_t cr_sl_count(const cr_skiplist *sl) { return sl ? sl->count : 0; }

void cr_sl_to_array(const cr_skiplist *sl, cr_kv **out, size_t *n) {
    *out = NULL; *n = 0;
    if (!sl || sl->count == 0) return;
    cr_kv *arr = (cr_kv *)malloc(sl->count * sizeof(*arr));
    if (!arr) return;
    size_t i = 0;
    for (cr_sl_node *p = sl->head->fwd[0]; p; p = p->fwd[0])
        arr[i++] = p->kv;
    *out = arr; *n = i;
}
