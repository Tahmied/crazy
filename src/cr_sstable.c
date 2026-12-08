#include "cr_sstable.h"
#include "cr_bloom.h"
#include "util.h"
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define SST_MAGIC "CRZYSST\0"
#define HDR 36
#define TOMBSTONE 0xFFFFFFFFu

struct cr_sstable {
    uint8_t *buf;
    size_t len;
    uint32_t count;
    uint8_t *bloom;
    size_t bloom_bits;
    unsigned k;
    const uint8_t *index;
    const uint8_t *data;
};

static int cmp_entry(const void *x, const void *y) {
    const cr_sst_entry *a = (const cr_sst_entry *)x;
    const cr_sst_entry *b = (const cr_sst_entry *)y;
    return cr_slice_cmp(a->key, b->key);
}

static int entry_at(const cr_sstable *t, size_t i, cr_slice *key, cr_slice *val, int *deleted) {
    const uint8_t *rec = t->index + i * 16;
    uint32_t ko = cr_le32(rec), kl = cr_le32(rec + 4);
    uint32_t vo = cr_le32(rec + 8), vl = cr_le32(rec + 12);
    key->data = t->data + ko; key->len = kl;
    *deleted = (vl == TOMBSTONE);
    if (*deleted) { val->data = NULL; val->len = 0; }
    else { val->data = t->data + vo; val->len = vl; }
    return 0;
}

cr_sstable *cr_sst_open(const char *path) {
    int fd = open(path, O_RDONLY);
    if (fd < 0) return NULL;
    struct stat st;
    if (fstat(fd, &st) != 0 || st.st_size < HDR) { close(fd); return NULL; }
    size_t len = (size_t)st.st_size;
    uint8_t *buf = (uint8_t *)malloc(len);
    if (!buf) { close(fd); return NULL; }
    if (cr_read_exact(fd, buf, len) != 0) { free(buf); close(fd); return NULL; }
    close(fd);
    if (memcmp(buf, SST_MAGIC, 8) != 0 || cr_le32(buf + 8) != 1) { free(buf); return NULL; }
    if (cr_crc32(buf + HDR, len - HDR) != cr_le32(buf + 32)) { free(buf); return NULL; }
    cr_sstable *t = (cr_sstable *)calloc(1, sizeof(*t));
    if (!t) { free(buf); return NULL; }
    t->buf = buf; t->len = len;
    t->count = cr_le32(buf + 12);
    size_t ibytes = cr_le32(buf + 16);
    size_t data_bytes = cr_le32(buf + 20);
    t->bloom_bits = cr_le32(buf + 24);
    size_t bloom_bytes = cr_le32(buf + 28);
    if (HDR + bloom_bytes + ibytes + data_bytes != len ||
        ibytes != (size_t)t->count * 16 || t->bloom_bits == 0) {
        free(buf); free(t); return NULL;
    }
    t->bloom = buf + HDR;
    t->k = 4;
    t->index = buf + HDR + bloom_bytes;
    t->data = t->index + ibytes;
    for (size_t i = 0; i < t->count; i++) {
        const uint8_t *rec = t->index + i * 16;
        uint32_t ko = cr_le32(rec), kl = cr_le32(rec + 4);
        uint32_t vo = cr_le32(rec + 8), vl = cr_le32(rec + 12);
        if ((size_t)ko + kl > data_bytes) { free(buf); free(t); return NULL; }
        if (vl != TOMBSTONE && (size_t)vo + vl > data_bytes) {
            free(buf); free(t); return NULL;
        }
    }
    return t;
}

void cr_sst_close(cr_sstable *t) {
    if (!t) return;
    free(t->buf); free(t);
}

int cr_sst_find(cr_sstable *t, cr_slice key, cr_slice *out, int *deleted) {
    if (!t) return CR_INVALID;
    cr_bloom bloom;
    bloom.bits = t->bloom; bloom.nbits = t->bloom_bits; bloom.k = t->k;
    if (!cr_bloom_maybe(&bloom, key)) return CR_NOT_FOUND;
    size_t lo = 0, hi = t->count;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        cr_slice k; cr_slice v; int del;
        entry_at(t, mid, &k, &v, &del);
        int c = cr_slice_cmp(k, key);
        if (c < 0) lo = mid + 1; else hi = mid;
    }
    if (lo >= t->count) return CR_NOT_FOUND;
    cr_slice k, v; int del;
    entry_at(t, lo, &k, &v, &del);
    if (!cr_slice_eq(k, key)) return CR_NOT_FOUND;
    *out = v; *deleted = del;
    return CR_OK;
}

size_t cr_sst_count(const cr_sstable *t) { return t ? t->count : 0; }

int cr_sst_foreach(cr_sstable *t, void *ctx, int (*fn)(void *, const cr_sst_entry *)) {
    if (!t || !fn) return CR_INVALID;
    for (size_t i = 0; i < t->count; i++) {
        cr_sst_entry e;
        int del;
        entry_at(t, i, &e.key, &e.value, &del);
        e.deleted = del;
        if (fn(ctx, &e) != 0) break;
    }
    return CR_OK;
}

int cr_sst_write(const char *path, const cr_sst_entry *entries, size_t n, int bits_per_key) {
    cr_sst_entry *sorted = NULL;
    if (n > 1) {
        sorted = (cr_sst_entry *)malloc(n * sizeof(*sorted));
        if (!sorted) return CR_ERR;
        memcpy(sorted, entries, n * sizeof(*sorted));
        qsort(sorted, n, sizeof(*sorted), cmp_entry);
        entries = sorted;
    }
    size_t bits = (n * (size_t)(bits_per_key > 0 ? bits_per_key : 10)) + 64;
    bits += (-bits) & 7;
    size_t bloom_bytes = bits / 8;
    uint8_t *bloom = (uint8_t *)calloc(bloom_bytes, 1);
    size_t data_bytes = 0;
    for (size_t i = 0; i < n; i++) {
        data_bytes += entries[i].key.len;
        if (!entries[i].deleted) data_bytes += entries[i].value.len;
    }
    size_t index_bytes = n * 16;
    size_t len = HDR + bloom_bytes + index_bytes + data_bytes;
    uint8_t *buf = (uint8_t *)calloc(len, 1);
    if (!bloom || !buf) { free(bloom); free(buf); free(sorted); return CR_ERR; }
    cr_bloom b;
    cr_bloom_init(&b, bloom, bits, 4);
    uint8_t *data = buf + HDR + bloom_bytes + index_bytes;
    uint8_t *index = buf + HDR + bloom_bytes;
    size_t off = 0;
    for (size_t i = 0; i < n; i++) {
        uint8_t *rec = index + i * 16;
        uint32_t kl = (uint32_t)entries[i].key.len;
        cr_put_le32(rec, (uint32_t)off);
        cr_put_le32(rec + 4, kl);
        memcpy(data + off, entries[i].key.data, kl);
        off += kl;
        cr_bloom_add(&b, entries[i].key);
        if (entries[i].deleted) {
            cr_put_le32(rec + 8, 0);
            cr_put_le32(rec + 12, TOMBSTONE);
        } else {
            uint32_t vl = (uint32_t)entries[i].value.len;
            cr_put_le32(rec + 8, (uint32_t)off);
            cr_put_le32(rec + 12, vl);
            if (vl) memcpy(data + off, entries[i].value.data, vl);
            off += vl;
        }
    }
    memcpy(buf + HDR, bloom, bloom_bytes);
    memcpy(buf, SST_MAGIC, 8);
    cr_put_le32(buf + 8, 1);
    cr_put_le32(buf + 12, (uint32_t)n);
    cr_put_le32(buf + 16, (uint32_t)index_bytes);
    cr_put_le32(buf + 20, (uint32_t)data_bytes);
    cr_put_le32(buf + 24, (uint32_t)bits);
    cr_put_le32(buf + 28, (uint32_t)bloom_bytes);
    cr_put_le32(buf + 32, cr_crc32(buf + HDR, len - HDR));
    char tmp[1024];
    int written = snprintf(tmp, sizeof(tmp), "%s.tmp", path);
    if (written < 0 || (size_t)written >= sizeof(tmp)) {
        free(bloom); free(buf); free(sorted);
        return CR_ERR;
    }
    int fd = open(tmp, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    int ok = fd >= 0 && cr_write_all(fd, buf, len) == 0 && fsync(fd) == 0;
    if (fd >= 0) close(fd);
    if (ok && rename(tmp, path) == 0) ok = 1; else ok = 0;
    if (!ok) unlink(tmp);
    int dfd = open(".", O_RDONLY);
    if (dfd >= 0) { fsync(dfd); close(dfd); }
    free(bloom); free(buf); free(sorted);
    return ok ? 0 : CR_IO;
}
