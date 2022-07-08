#ifndef CR_SSTABLE_H
#define CR_SSTABLE_H
#include "crazy.h"
#include <stddef.h>
typedef struct cr_sstable cr_sstable;
typedef struct { cr_slice key, value; int deleted; } cr_sst_entry;
cr_sstable *cr_sst_open(const char *path);
void cr_sst_close(cr_sstable *t);
int cr_sst_find(cr_sstable *t, cr_slice key, cr_slice *out, int *deleted);
size_t cr_sst_count(const cr_sstable *t);
int cr_sst_foreach(cr_sstable *t, void *ctx, int (*fn)(void *, const cr_sst_entry *));
int cr_sst_write(const char *path, const cr_sst_entry *entries, size_t n, int bits_per_key);
#endif
