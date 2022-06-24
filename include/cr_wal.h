#ifndef CR_WAL_H
#define CR_WAL_H
#include "crazy.h"
#include <stddef.h>
typedef struct {
    uint8_t *key; uint32_t klen;
    uint8_t *val; uint32_t vlen;
    int deleted;
} cr_wal_record;
typedef struct {
    cr_wal_record *items;
    size_t n, cap;
} cr_wal_log;
int cr_wal_append(int fd, cr_slice key, cr_slice value, int deleted);
int cr_wal_replay(const char *path, cr_wal_log *out);
int cr_wal_truncate(const char *path);
void cr_wal_log_free(cr_wal_log *log);
cr_slice cr_slice_empty(void);
#endif
