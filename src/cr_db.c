/* Database orchestration: memtable + WAL + immutable SSTables. */
#include "crazy.h"
#include "cr_hashmap.h"
#include "cr_skiplist.h"
#include "cr_sstable.h"
#include "cr_wal.h"
#include "util.h"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

struct cr_db {
    char *path;
    char *wal_path;
    size_t memtable_limit;
    int sync_wal;
    int bloom_bits_per_key;
    cr_skiplist *mem;
    size_t mem_bytes;
    cr_sstable **tables;   /* newest first */
    uint64_t *ids;
    size_t ntables;
    uint64_t next_id;
    char err[256];
};

/* Implemented below; declared here so the lifecycle code can call them. */
static cr_status cr_db_flush_mem(cr_db *db);
static cr_status cr_db_recover_wal(cr_db *db);
static cr_status cr_db_merge_all(cr_db *db, cr_kv **out, size_t *n);
static void cr_kv_free(cr_kv *kv, size_t n);
static void cr_db_path(char *out, size_t n, const char *dir, const char *name);

static void cr_db_seterr(cr_db *db, const char *msg) {
    snprintf(db->err, sizeof(db->err), "%s", msg);
}

static void cr_db_path(char *out, size_t n, const char *dir, const char *name) {
    snprintf(out, n, "%s/%s", dir, name);
}

static int cmp_id(const void *x, const void *y) {
    uint64_t a = *(const uint64_t *)x, b = *(const uint64_t *)y;
    return (a > b) - (a < b);
}

static int cr_db_load_tables(cr_db *db) {
    DIR *dir = opendir(db->path);
    if (!dir) return -1;
    struct dirent *ent;
    uint64_t *ids = NULL;
    size_t n = 0, cap = 0;
    while ((ent = readdir(dir)) != NULL) {
        char *dot = strrchr(ent->d_name, '.');
        if (!dot || strcmp(dot, ".sst") != 0) continue;
        if (dot == ent->d_name) continue;
        char *end = NULL;
        errno = 0;
        unsigned long long v = strtoull(ent->d_name, &end, 10);
        if (errno || end != dot) continue;
        if (n == cap) {
            size_t nc = cap ? cap * 2 : 8;
            uint64_t *p = (uint64_t *)realloc(ids, nc * sizeof(*p));
            if (!p) break;
            ids = p; cap = nc;
        }
        ids[n++] = (uint64_t)v;
    }
    closedir(dir);
    if (n > 1) qsort(ids, n, sizeof(*ids), cmp_id);
    db->tables = (cr_sstable **)calloc(n ? n : 1, sizeof(*db->tables));
    db->ids = (uint64_t *)calloc(n ? n : 1, sizeof(*db->ids));
    if (!db->tables || !db->ids) { free(ids); return -1; }
    for (size_t i = 0; i < n; i++) {
        char name[64], path[1024];
        snprintf(name, sizeof(name), "%llu.sst", (unsigned long long)ids[i]);
        cr_db_path(path, sizeof(path), db->path, name);
        cr_sstable *t = cr_sst_open(path);
        if (!t) { free(ids); return -1; }
        size_t at = n - 1 - i; /* newest first */
        db->tables[at] = t;
        db->ids[at] = ids[i];
    }
    db->ntables = n;
    db->next_id = n ? ids[n - 1] + 1 : 1;
    free(ids);
    return 0;
}

void cr_options_defaults(cr_options *opt) {
    memset(opt, 0, sizeof(*opt));
    opt->memtable_limit = 64 * 1024;
    opt->sync_wal = 1;
    opt->bloom_bits_per_key = 10;
}

cr_db *cr_db_open_opts(const cr_options *opt) {
    if (!opt || !opt->path) return NULL;
    cr_db *db = (cr_db *)calloc(1, sizeof(*db));
    if (!db) return NULL;
    db->path = cr_strdup(opt->path);
    char walname[1024];
    snprintf(walname, sizeof(walname), "wal.log");
    db->wal_path = (char *)malloc(strlen(opt->path) + strlen(walname) + 2);
    if (!db->path || !db->wal_path) { free(db->path); free(db->wal_path); free(db); return NULL; }
    cr_db_path(db->wal_path, strlen(opt->path) + strlen(walname) + 2, opt->path, walname);
    db->memtable_limit = opt->memtable_limit ? opt->memtable_limit : 64 * 1024;
    db->sync_wal = opt->sync_wal;
    db->bloom_bits_per_key = opt->bloom_bits_per_key ? opt->bloom_bits_per_key : 10;
    db->mem = cr_sl_new();
    if (!db->mem) { free(db->path); free(db->wal_path); free(db); return NULL; }
    if (mkdir(db->path, 0755) != 0 && errno != EEXIST) {
        cr_db_seterr(db, "cannot create database directory");
        cr_db_close(db);
        return NULL;
    }
    if (cr_db_load_tables(db) != 0) {
        cr_db_seterr(db, "cannot load SSTables");
        cr_db_close(db);
        return NULL;
    }
    if (cr_db_recover_wal(db) != CR_OK) {
        cr_db_seterr(db, "cannot replay WAL");
        cr_db_close(db);
        return NULL;
    }
    return db;
}

cr_db *cr_db_open(const char *path) {
    cr_options opt;
    cr_options_defaults(&opt);
    opt.path = path;
    return cr_db_open_opts(&opt);
}

const char *cr_db_last_error(const cr_db *db) {
    return db ? db->err : "invalid database handle";
}

void cr_db_close(cr_db *db) {
    if (!db) return;
    if (db->mem && cr_sl_count(db->mem)) (void)cr_db_flush_mem(db);
    cr_sl_free(db->mem);
    for (size_t i = 0; i < db->ntables; i++) cr_sst_close(db->tables[i]);
    free(db->tables); free(db->ids);
    free(db->path); free(db->wal_path);
    free(db);
}

/* --- writes and point reads ------------------------------------------------ */
static cr_status cr_db_append_wal(cr_db *db, cr_slice key, cr_slice value, int deleted) {
    int fd = open(db->wal_path, O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (fd < 0) { cr_db_seterr(db, "cannot open WAL for append"); return CR_IO; }
    int rc = cr_wal_append(fd, key, value, deleted);
    if (rc == 0 && db->sync_wal) rc = fsync(fd);
    close(fd);
    if (rc != 0) { cr_db_seterr(db, "WAL append failed"); return CR_IO; }
    return CR_OK;
}

cr_status cr_db_put(cr_db *db, cr_slice key, cr_slice value) {
    if (!db || key.len == 0 || key.len > (1u << 18) || value.len > (1u << 24))
        return CR_INVALID;
    cr_status st = cr_db_append_wal(db, key, value, 0);
    if (st != CR_OK) return st;
    st = cr_sl_put(db->mem, key, value, 0);
    if (st == CR_OK) {
        db->mem_bytes += key.len + value.len;
        if (db->mem_bytes >= db->memtable_limit) return cr_db_flush_mem(db);
    }
    return st;
}

cr_status cr_db_delete(cr_db *db, cr_slice key) {
    if (!db || key.len == 0) return CR_INVALID;
    cr_status st = cr_db_append_wal(db, key, cr_slice_empty(), 1);
    if (st != CR_OK) return st;
    st = cr_sl_put(db->mem, key, cr_slice_empty(), 1);
    if (st == CR_OK) {
        db->mem_bytes += key.len + 4;
        if (db->mem_bytes >= db->memtable_limit) return cr_db_flush_mem(db);
    }
    return st;
}

cr_status cr_db_get(cr_db *db, cr_slice key, uint8_t **out, size_t *out_len) {
    if (!db || !out || key.len == 0) return CR_INVALID;
    *out = NULL; *out_len = 0;
    cr_slice v; int deleted = 0;
    if (cr_sl_get(db->mem, key, &v, &deleted) == CR_OK) {
        if (deleted) return CR_NOT_FOUND;
        uint8_t *p = (uint8_t *)malloc(v.len ? v.len : 1);
        if (!p) return CR_ERR;
        if (v.len) memcpy(p, v.data, v.len);
        *out = p; *out_len = v.len;
        return CR_OK;
    }
    for (size_t i = 0; i < db->ntables; i++) {
        cr_slice tv;
        if (cr_sst_find(db->tables[i], key, &tv, &deleted) == CR_OK) {
            if (deleted) return CR_NOT_FOUND;
            uint8_t *p = (uint8_t *)malloc(tv.len ? tv.len : 1);
            if (!p) return CR_ERR;
            if (tv.len) memcpy(p, tv.data, tv.len);
            *out = p; *out_len = tv.len;
            return CR_OK;
        }
    }
    return CR_NOT_FOUND;
}

/* --- recovery ------------------------------------------------------------- */
static cr_status cr_db_recover_wal(cr_db *db) {
    cr_wal_log log;
    if (cr_wal_replay(db->wal_path, &log) != 0) return CR_IO;
    for (size_t i = 0; i < log.n; i++) {
        cr_wal_record *rec = &log.items[i];
        cr_slice key = cr_slice_make(rec->key, rec->klen);
        cr_slice val = cr_slice_make(rec->val, rec->vlen);
        if (cr_sl_put(db->mem, key, val, rec->deleted) == CR_OK)
            db->mem_bytes += rec->klen + rec->vlen + 4;
    }
    cr_wal_log_free(&log);
    return CR_OK;
}

/* --- memtable flush ------------------------------------------------------- */
static cr_status cr_db_flush_mem(cr_db *db) {
    if (!db || cr_sl_count(db->mem) == 0) return CR_OK;
    cr_kv *items = NULL;
    size_t n = 0;
    cr_sl_to_array(db->mem, &items, &n);
    if (!items) return CR_ERR;
    cr_sst_entry *entries = (cr_sst_entry *)calloc(n, sizeof(*entries));
    if (!entries) { free(items); return CR_ERR; }
    for (size_t i = 0; i < n; i++) {
        entries[i].key = items[i].key;
        entries[i].value = items[i].value;
        entries[i].deleted = items[i].deleted;
    }
    char name[64], path[1024];
    snprintf(name, sizeof(name), "%llu.sst", (unsigned long long)db->next_id);
    cr_db_path(path, sizeof(path), db->path, name);
    if (cr_sst_write(path, entries, n, db->bloom_bits_per_key) != 0) {
        cr_db_seterr(db, "SSTable write failed");
        free(entries); free(items);
        return CR_IO;
    }
    cr_sstable *t = cr_sst_open(path);
    free(entries);
    if (!t) { free(items); cr_db_seterr(db, "SSTable verification failed"); return CR_IO; }
    cr_sstable **nt = (cr_sstable **)realloc(db->tables, (db->ntables + 1) * sizeof(*nt));
    uint64_t *ni = (uint64_t *)realloc(db->ids, (db->ntables + 1) * sizeof(*ni));
    if (!nt || !ni) { cr_sst_close(t); free(nt); free(ni); free(items); return CR_ERR; }
    db->tables = nt; db->ids = ni;
    memmove(db->tables + 1, db->tables, db->ntables * sizeof(*db->tables));
    memmove(db->ids + 1, db->ids, db->ntables * sizeof(*db->ids));
    db->tables[0] = t;
    db->ids[0] = db->next_id++;
    db->ntables++;
    free(items);
    cr_sl_free(db->mem);
    db->mem = cr_sl_new();
    db->mem_bytes = 0;
    (void)cr_wal_truncate(db->wal_path);
    return CR_OK;
}

cr_status cr_db_flush(cr_db *db) {
    if (!db) return CR_INVALID;
    return cr_db_flush_mem(db);
}

/* --- merged iteration ----------------------------------------------------- */
struct cr_iter {
    cr_kv *items;
    size_t n, pos;
    cr_slice prefix;
    int has_prefix;
};

static void cr_kv_release(cr_kv *kv) {
    free((void *)kv->key.data);
    free((void *)kv->value.data);
    kv->key.data = NULL;
    kv->value.data = NULL;
}

static void cr_kv_free(cr_kv *kv, size_t n) {
    for (size_t i = 0; i < n; i++) cr_kv_release(&kv[i]);
    free(kv);
}

static cr_kv cr_kv_dup(const cr_kv *src) {
    cr_kv dst;
    dst.key.data = (const uint8_t *)malloc(src->key.len ? src->key.len : 1);
    dst.key.len = src->key.len;
    dst.value.data = (const uint8_t *)malloc(src->value.len ? src->value.len : 1);
    dst.value.len = src->value.len;
    dst.deleted = src->deleted;
    if (src->key.len) memcpy((void *)dst.key.data, src->key.data, src->key.len);
    if (src->value.len) memcpy((void *)dst.value.data, src->value.data, src->value.len);
    return dst;
}

struct gather_ctx {
    cr_kv *items;
    size_t n, cap;
};

static int gather_entry(void *p, const cr_sst_entry *e) {
    struct gather_ctx *g = (struct gather_ctx *)p;
    if (g->n == g->cap) {
        size_t nc = g->cap ? g->cap * 2 : 32;
        cr_kv *q = (cr_kv *)realloc(g->items, nc * sizeof(*q));
        if (!q) return 1;
        g->items = q; g->cap = nc;
    }
    cr_kv src = { e->key, e->value, e->deleted };
    g->items[g->n++] = cr_kv_dup(&src);
    return 0;
}

static cr_status cr_db_merge_all(cr_db *db, cr_kv **out, size_t *n) {
    *out = NULL; *n = 0;
    if (!db) return CR_INVALID;
    struct gather_ctx g = { NULL, 0, 0 };
    cr_kv *mem_items = NULL;
    size_t mem_n = 0;
    cr_sl_to_array(db->mem, &mem_items, &mem_n);
    for (size_t i = 0; i < mem_n; i++) {
        if (g.n == g.cap) {
            size_t nc = g.cap ? g.cap * 2 : 32;
            cr_kv *q = (cr_kv *)realloc(g.items, nc * sizeof(*q));
            if (!q) { free(g.items); free(mem_items); return CR_ERR; }
            g.items = q; g.cap = nc;
        }
        g.items[g.n++] = cr_kv_dup(&mem_items[i]);
    }
    free(mem_items);
    for (size_t t = 0; t < db->ntables; t++)
        cr_sst_foreach(db->tables[t], &g, gather_entry);

    cr_hashmap *seen = cr_map_new(g.n + 1);
    if (!seen) { cr_kv_free(g.items, g.n); return CR_ERR; }
    cr_kv *out_items = (cr_kv *)malloc((g.n ? g.n : 1) * sizeof(*out_items));
    if (!out_items) { cr_map_free(seen); cr_kv_free(g.items, g.n); return CR_ERR; }
    size_t kept = 0;
    for (size_t i = 0; i < g.n; i++) {
        if (cr_map_get(seen, g.items[i].key, NULL) == CR_OK) {
            cr_kv_release(&g.items[i]);
            continue;
        }
        cr_map_put(seen, g.items[i].key, cr_slice_empty());
        out_items[kept++] = g.items[i];
    }
    cr_map_free(seen);
    free(g.items);
    *out = out_items; *n = kept;
    return CR_OK;
}

size_t cr_db_count(cr_db *db) {
    cr_kv *items = NULL; size_t n = 0;
    if (cr_db_merge_all(db, &items, &n) != CR_OK) return 0;
    size_t live = 0;
    for (size_t i = 0; i < n; i++) if (!items[i].deleted) live++;
    cr_kv_free(items, n);
    return live;
}

static int cmp_kv(const void *x, const void *y) {
    return cr_slice_cmp(((const cr_kv *)x)->key, ((const cr_kv *)y)->key);
}

static cr_iter *make_iter(cr_db *db, cr_slice prefix, int has_prefix) {
    cr_iter *it = (cr_iter *)calloc(1, sizeof(*it));
    if (!it) return NULL;
    cr_kv *items = NULL; size_t n = 0;
    if (cr_db_merge_all(db, &items, &n) != CR_OK) { free(it); return NULL; }
    size_t kept = 0;
    for (size_t i = 0; i < n; i++) {
        if (items[i].deleted) { cr_kv_release(&items[i]); continue; }
        if (has_prefix) {
            size_t m = prefix.len < items[i].key.len ? prefix.len : items[i].key.len;
            if (memcmp(prefix.data, items[i].key.data, m) != 0 || prefix.len > items[i].key.len) {
                cr_kv_release(&items[i]);
                continue;
            }
        }
        if (kept != i) {
            items[kept] = items[i];
            items[i].key.data = NULL;
            items[i].value.data = NULL;
        }
        kept++;
    }
    if (kept > 1) qsort(items, kept, sizeof(*items), cmp_kv);
    it->items = items; it->n = kept;
    it->prefix = prefix; it->has_prefix = has_prefix;
    return it;
}

cr_iter *cr_iter_new(cr_db *db) {
    return make_iter(db, cr_slice_empty(), 0);
}

cr_iter *cr_iter_prefix(cr_db *db, cr_slice prefix) {
    return make_iter(db, prefix, 1);
}

int cr_iter_next(cr_iter *it, cr_slice *key, cr_slice *value) {
    if (!it || it->pos >= it->n) return 0;
    cr_kv *kv = &it->items[it->pos++];
    if (key) *key = kv->key;
    if (value) *value = kv->value;
    return 1;
}

void cr_iter_free(cr_iter *it) {
    if (!it) return;
    cr_kv_free(it->items, it->n);
    free(it);
}

/* --- compaction ----------------------------------------------------------- */
cr_status cr_db_compact(cr_db *db) {
    if (!db) return CR_INVALID;
    cr_status st = cr_db_flush_mem(db);
    if (st != CR_OK) return st;
    cr_kv *items = NULL; size_t n = 0;
    st = cr_db_merge_all(db, &items, &n);
    if (st != CR_OK) return st;
    size_t kept = 0;
    for (size_t i = 0; i < n; i++) {
        if (items[i].deleted) { cr_kv_release(&items[i]); continue; }
        if (kept != i) {
            items[kept] = items[i];
            items[i].key.data = NULL;
            items[i].value.data = NULL;
        }
        kept++;
    }
    cr_sst_entry *entries = (cr_sst_entry *)calloc(kept ? kept : 1, sizeof(*entries));
    if (!entries) { cr_kv_free(items, n); return CR_ERR; }
    for (size_t i = 0; i < kept; i++) {
        entries[i].key = items[i].key;
        entries[i].value = items[i].value;
        entries[i].deleted = 0;
    }
    char name[64], path[1024];
    snprintf(name, sizeof(name), "%llu.sst", (unsigned long long)db->next_id);
    cr_db_path(path, sizeof(path), db->path, name);
    st = cr_sst_write(path, entries, kept, db->bloom_bits_per_key);
    free(entries);
    if (st != CR_OK) { cr_kv_free(items, n); return st; }

    /* Validate and allocate the replacement before retiring any old table. */
    cr_sstable *t = cr_sst_open(path);
    if (!t) { cr_kv_free(items, n); return CR_IO; }
    cr_sstable **nt = (cr_sstable **)malloc(sizeof(*nt));
    uint64_t *ni = (uint64_t *)malloc(sizeof(*ni));
    if (!nt || !ni) {
        cr_sst_close(t); free(nt); free(ni);
        cr_kv_free(items, n);
        return CR_ERR;
    }

    for (size_t i = 0; i < db->ntables; i++) {
        char old[1024];
        snprintf(name, sizeof(name), "%llu.sst", (unsigned long long)db->ids[i]);
        cr_db_path(old, sizeof(old), db->path, name);
        unlink(old);
        cr_sst_close(db->tables[i]);
    }
    free(db->tables); free(db->ids);
    db->tables = nt;
    db->ids = ni;
    db->tables[0] = t;
    db->ids[0] = db->next_id++;
    db->ntables = 1;
    cr_kv_free(items, n);
    return CR_OK;
}

/* --- diagnostics ---------------------------------------------------------- */
uint64_t cr_db_estimate_size(cr_db *db) {
    if (!db) return 0;
    uint64_t total = 0;
    struct stat st;
    char name[64], path[1024];
    for (size_t i = 0; i < db->ntables; i++) {
        snprintf(name, sizeof(name), "%llu.sst", (unsigned long long)db->ids[i]);
        cr_db_path(path, sizeof(path), db->path, name);
        if (stat(path, &st) == 0) total += (uint64_t)st.st_size;
    }
    if (stat(db->wal_path, &st) == 0) total += (uint64_t)st.st_size;
    return total;
}

cr_status cr_db_verify(cr_db *db, char **report) {
    if (!db) return CR_INVALID;
    if (report) *report = NULL;
    size_t bad = 0;
    size_t cap = 128 + db->ntables * 96;
    char *text = (char *)malloc(cap);
    if (!text) return CR_ERR;
    int off = snprintf(text, cap, "tables: %zu\nlive keys: %zu\n",
                       db->ntables, cr_db_count(db));
    char name[64], path[1024];
    for (size_t i = 0; i < db->ntables && off < (int)cap; i++) {
        snprintf(name, sizeof(name), "%llu.sst", (unsigned long long)db->ids[i]);
        cr_db_path(path, sizeof(path), db->path, name);
        int fd = open(path, O_RDONLY);
        int ok = 0;
        if (fd >= 0) {
            struct stat st;
            if (fstat(fd, &st) == 0 && st.st_size >= 36) {
                size_t len = (size_t)st.st_size;
                uint8_t *buf = (uint8_t *)malloc(len);
                if (buf && cr_read_exact(fd, buf, len) == 0) {
                    ok = (memcmp(buf, "CRZYSST\0", 8) == 0 &&
                          cr_crc32(buf + 36, len - 36) == cr_le32(buf + 32));
                }
                free(buf);
            }
            close(fd);
        }
        if (!ok) bad++;
        off += snprintf(text + off, cap - (size_t)off,
                        "  %s: %s\n", name, ok ? "ok" : "CORRUPT");
    }
    if (report) *report = text;
    else free(text);
    return bad ? CR_IO : CR_OK;
}

cr_status cr_db_sync(cr_db *db) {
    if (!db) return CR_INVALID;
    int fd = open(db->wal_path, O_RDONLY);
    if (fd < 0) return CR_OK; /* nothing to sync */
    int rc = fsync(fd);
    close(fd);
    return rc == 0 ? CR_OK : CR_IO;
}

cr_status cr_db_backup(cr_db *db, const char *dest) {
    if (!db || !dest) return CR_INVALID;
    if (mkdir(dest, 0755) != 0 && errno != EEXIST) return CR_IO;
    char name[64], src[1024], dst[1024];
    for (size_t i = 0; i < db->ntables; i++) {
        snprintf(name, sizeof(name), "%llu.sst", (unsigned long long)db->ids[i]);
        cr_db_path(src, sizeof(src), db->path, name);
        cr_db_path(dst, sizeof(dst), dest, name);
        int in = open(src, O_RDONLY), out = open(dst, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (in < 0 || out < 0) { if (in >= 0) close(in); if (out >= 0) close(out); return CR_IO; }
        uint8_t buf[16384];
        ssize_t n;
        while ((n = read(in, buf, sizeof(buf))) > 0)
            if (cr_write_all(out, buf, (size_t)n) != 0) { close(in); close(out); return CR_IO; }
        close(in); close(out);
    }
    cr_db_path(src, sizeof(src), db->path, "wal.log");
    cr_db_path(dst, sizeof(dst), dest, "wal.log");
    int in = open(src, O_RDONLY);
    if (in >= 0) {
        int out = open(dst, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (out < 0) { close(in); return CR_IO; }
        uint8_t buf[16384];
        ssize_t n;
        while ((n = read(in, buf, sizeof(buf))) > 0)
            if (cr_write_all(out, buf, (size_t)n) != 0) { close(in); close(out); return CR_IO; }
        close(in); close(out);
    }
    return CR_OK;
}
