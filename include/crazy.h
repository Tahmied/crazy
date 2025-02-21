/* crazy - a compact log-structured key/value engine. */
#ifndef CRAZY_H
#define CRAZY_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define CRZY_VERSION "0.3.1"

typedef enum {
    CR_OK         = 0,
    CR_NOT_FOUND  = 1,
    CR_ERR        = -1,
    CR_INVALID    = -2,
    CR_IO         = -3
} cr_status;

typedef struct cr_db cr_db;
typedef struct cr_iter cr_iter;

typedef struct {
    const uint8_t *data;
    size_t len;
} cr_slice;

cr_slice cr_slice_make(const void *data, size_t len);
cr_slice cr_slice_cstr(const char *s);
cr_slice cr_slice_empty(void);
int cr_slice_cmp(cr_slice a, cr_slice b);
int cr_slice_eq(cr_slice a, cr_slice b);

typedef struct {
    const char *path;          /* directory holding the database */
    size_t memtable_limit;     /* bytes before a memtable flush   */
    int sync_wal;              /* fsync every WAL append          */
    int bloom_bits_per_key;    /* Bloom filter density            */
    int verify_checksums;      /* validate SSTable CRC on open    */
    int prefix_iteration;      /* cr_iter_prefix filter enabled   */
} cr_options;

void cr_options_defaults(cr_options *opt);

cr_db *cr_db_open(const char *path);
cr_db *cr_db_open_opts(const cr_options *opt);
void   cr_db_close(cr_db *db);

cr_status cr_db_put(cr_db *db, cr_slice key, cr_slice value);
cr_status cr_db_get(cr_db *db, cr_slice key, uint8_t **out, size_t *out_len);
cr_status cr_db_delete(cr_db *db, cr_slice key);
cr_status cr_db_flush(cr_db *db);
cr_status cr_db_compact(cr_db *db);
cr_status cr_db_sync(cr_db *db);
cr_status cr_db_backup(cr_db *db, const char *dest);
cr_status cr_db_verify(cr_db *db, char **report);
size_t    cr_db_count(cr_db *db);
uint64_t  cr_db_estimate_size(cr_db *db);
const char *cr_db_last_error(const cr_db *db);

cr_iter *cr_iter_new(cr_db *db);
cr_iter *cr_iter_prefix(cr_db *db, cr_slice prefix);
int      cr_iter_next(cr_iter *it, cr_slice *key, cr_slice *value);
void     cr_iter_free(cr_iter *it);

#ifdef __cplusplus
}
#endif
#endif
