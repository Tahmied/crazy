#include "cr_wal.h"
#include "util.h"
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define WAL_MAGIC 0x5245434Bu /* "RECK" */
#define REC_HDR   16
#define MAX_KEY   (1u << 20)
#define MAX_VAL   (1u << 24)

static unsigned char *dup_bytes(const uint8_t *p, size_t n) {
    unsigned char *q = (unsigned char *)malloc(n ? n : 1);
    if (q && n) memcpy(q, p, n);
    return q;
}

int cr_wal_append(int fd, cr_slice key, cr_slice value, int deleted) {
    if (key.len == 0 || key.len > MAX_KEY || value.len > MAX_VAL) return -1;
    uint8_t hdr[REC_HDR];
    cr_put_le32(hdr + 0, WAL_MAGIC);
    cr_put_le32(hdr + 4, (uint32_t)key.len);
    cr_put_le32(hdr + 8, deleted ? 0xFFFFFFFFu : (uint32_t)value.len);
    uint32_t crc = cr_crc32(key.data, key.len);
    if (!deleted) {
        uint8_t *tmp = (uint8_t *)malloc(key.len + value.len);
        if (!tmp) return -1;
        memcpy(tmp, key.data, key.len);
        if (value.len) memcpy(tmp + key.len, value.data, value.len);
        crc = cr_crc32(tmp, key.len + value.len);
        free(tmp);
    }
    cr_put_le32(hdr + 12, crc);
    if (cr_write_all(fd, hdr, REC_HDR) != 0) return -1;
    if (cr_write_all(fd, key.data, key.len) != 0) return -1;
    if (!deleted && value.len && cr_write_all(fd, value.data, value.len) != 0) return -1;
    return 0;
}

int cr_wal_replay(const char *path, cr_wal_log *out) {
    out->items = NULL; out->n = out->cap = 0;
    int fd = open(path, O_RDONLY);
    if (fd < 0) return 0; /* no WAL yet */
    uint8_t hdr[REC_HDR];
    for (;;) {
        off_t start = lseek(fd, 0, SEEK_CUR);
        int rc = cr_read_exact(fd, hdr, REC_HDR);
        if (rc == 1 && start >= 0) { (void)ftruncate(fd, start); break; }
        if (rc != 0) break;
        if (cr_le32(hdr) != WAL_MAGIC) break;
        uint32_t klen = cr_le32(hdr + 4), vlen = cr_le32(hdr + 8);
        uint32_t crc = cr_le32(hdr + 12);
        int deleted = (vlen == 0xFFFFFFFFu);
        if (klen == 0 || klen > MAX_KEY || (!deleted && vlen > MAX_VAL)) break;
        uint8_t *key = (uint8_t *)malloc(klen);
        uint8_t *val = NULL;
        if (!key) break;
        if (cr_read_exact(fd, key, klen) != 0) { free(key); break; }
        uint32_t want = crc;
        uint32_t got;
        if (deleted) {
            got = cr_crc32(key, klen);
        } else {
            val = (uint8_t *)malloc(vlen ? vlen : 1);
            if (!val) { free(key); break; }
            if (vlen && cr_read_exact(fd, val, vlen) != 0) { free(key); free(val); break; }
            uint8_t *tmp = (uint8_t *)malloc(klen + vlen);
            if (!tmp) { free(key); free(val); break; }
            memcpy(tmp, key, klen);
            if (vlen) memcpy(tmp + klen, val, vlen);
            got = cr_crc32(tmp, klen + vlen);
            free(tmp);
        }
        if (got != want) {
            free(key); free(val);
            if (start >= 0) (void)ftruncate(fd, start);
            break; /* discard the torn tail */
        }
        if (out->n == out->cap) {
            size_t nc = out->cap ? out->cap * 2 : 16;
            cr_wal_record *p = (cr_wal_record *)realloc(out->items, nc * sizeof(*p));
            if (!p) { free(key); free(val); break; }
            out->items = p; out->cap = nc;
        }
        cr_wal_record *rec = &out->items[out->n++];
        rec->key = key; rec->klen = klen;
        rec->val = val; rec->vlen = deleted ? 0 : vlen;
        rec->deleted = deleted;
    }
    close(fd);
    return 0;
}

int cr_wal_truncate(const char *path) {
    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) return -1;
    close(fd);
    return 0;
}

void cr_wal_log_free(cr_wal_log *log) {
    if (!log) return;
    for (size_t i = 0; i < log->n; i++) {
        free(log->items[i].key);
        free(log->items[i].val);
    }
    free(log->items);
    log->items = NULL; log->n = log->cap = 0;
}
