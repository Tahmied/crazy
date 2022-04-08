#ifndef CR_HASHMAP_H
#define CR_HASHMAP_H
#include "crazy.h"
#include <stddef.h>
typedef struct cr_hashmap cr_hashmap;
cr_hashmap *cr_map_new(size_t initial_cap);
void cr_map_free(cr_hashmap *m);
cr_status cr_map_put(cr_hashmap *m, cr_slice key, cr_slice value);
cr_status cr_map_get(cr_hashmap *m, cr_slice key, cr_slice *out);
cr_status cr_map_del(cr_hashmap *m, cr_slice key);
size_t cr_map_count(const cr_hashmap *m);
#endif
