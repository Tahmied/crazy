#include "cr_hashmap.h"
#include "util.h"
#include <stdlib.h>
#include <string.h>

#define EMPTY 0
#define FULL  1
#define TOMB  2

typedef struct { cr_slice key, value; unsigned char state; } cr_map_entry;
struct cr_hashmap {
    cr_map_entry *slots;
    size_t cap, used, tombs;
};

static unsigned char *dup_bytes(const uint8_t *p, size_t n) {
    unsigned char *q = (unsigned char *)malloc(n ? n : 1);
    if (q && n) memcpy(q, p, n);
    return q;
}

static size_t probe(const cr_hashmap *m, cr_slice key, int for_write) {
    size_t mask = m->cap - 1;
    size_t i = (size_t)cr_fnv1a64(key.data, key.len) & mask;
    size_t first_tomb = (size_t)-1;
    for (size_t n = 0; n < m->cap; n++) {
        cr_map_entry *e = &m->slots[i];
        if (e->state == EMPTY)
            return for_write && first_tomb != (size_t)-1 ? first_tomb : i;
        if (e->state == TOMB) {
            if (for_write && first_tomb == (size_t)-1) first_tomb = i;
        } else if (e->state == FULL && cr_slice_eq(e->key, key)) {
            return i;
        }
        i = (i + 1) & mask;
    }
    return for_write && first_tomb != (size_t)-1 ? first_tomb : (size_t)-1;
}

static int map_resize(cr_hashmap *m, size_t ncap) {
    cr_map_entry *slots = (cr_map_entry *)calloc(ncap, sizeof(*slots));
    if (!slots) return -1;
    cr_map_entry *old = m->slots;
    size_t oldcap = m->cap;
    m->slots = slots; m->cap = ncap; m->used = 0; m->tombs = 0;
    for (size_t i = 0; i < oldcap; i++) {
        if (old && old[i].state == FULL) {
            size_t j = probe(m, old[i].key, 1);
            m->slots[j] = old[i];
            m->used++;
        }
    }
    free(old);
    return 0;
}

cr_hashmap *cr_map_new(size_t initial_cap) {
    cr_hashmap *m = (cr_hashmap *)calloc(1, sizeof(*m));
    if (!m) return NULL;
    size_t cap = 16;
    while (cap < initial_cap * 2) cap <<= 1;
    if (map_resize(m, cap) != 0) { free(m); return NULL; }
    return m;
}

void cr_map_free(cr_hashmap *m) {
    if (!m) return;
    for (size_t i = 0; i < m->cap; i++) {
        if (m->slots[i].state == FULL) {
            free((void *)m->slots[i].key.data);
            free((void *)m->slots[i].value.data);
        }
    }
    free(m->slots); free(m);
}

cr_status cr_map_put(cr_hashmap *m, cr_slice key, cr_slice value) {
    if (!m || key.len == 0) return CR_INVALID;
    if ((m->used + m->tombs + 1) * 10 >= m->cap * 7)
        if (map_resize(m, m->cap * 2) != 0) return CR_ERR;
    size_t i = probe(m, key, 1);
    if (i == (size_t)-1) return CR_ERR;
    cr_map_entry *e = &m->slots[i];
    if (e->state == FULL) {
        free((void *)e->value.data);
    } else {
        if (e->state == TOMB) m->tombs--;
        e->key.data = dup_bytes(key.data, key.len);
        e->key.len = key.len;
        m->used++;
    }
    e->value.data = dup_bytes(value.data, value.len);
    e->value.len = value.len;
    e->state = FULL;
    return CR_OK;
}

cr_status cr_map_get(cr_hashmap *m, cr_slice key, cr_slice *out) {
    if (!m) return CR_INVALID;
    size_t i = probe(m, key, 0);
    if (i == (size_t)-1 || m->slots[i].state != FULL) return CR_NOT_FOUND;
    if (out) *out = m->slots[i].value;
    return CR_OK;
}

cr_status cr_map_del(cr_hashmap *m, cr_slice key) {
    if (!m) return CR_INVALID;
    size_t i = probe(m, key, 0);
    if (i == (size_t)-1 || m->slots[i].state != FULL) return CR_NOT_FOUND;
    cr_map_entry *e = &m->slots[i];
    free((void *)e->key.data);
    free((void *)e->value.data);
    e->key.data = e->value.data = NULL;
    e->key.len = e->value.len = 0;
    e->state = TOMB;
    m->used--; m->tombs++;
    if (m->tombs > m->used) (void)map_resize(m, m->cap);
    return CR_OK;
}

size_t cr_map_count(const cr_hashmap *m) { return m ? m->used : 0; }
