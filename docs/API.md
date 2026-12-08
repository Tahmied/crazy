# Public API reference

All public functions are declared in `include/crazy.h`, which is the only
header an embedder needs. Two ownership rules matter:

- `cr_slice` is a **borrowed** view; the caller owns the backing bytes.
- A value returned by `cr_db_get` is an **owned** copy and must be `free`d.

## Status codes

`CR_OK`, `CR_NOT_FOUND`, `CR_ERR`, `CR_INVALID` and `CR_IO`.

## Lifecycle

```c
cr_options opt;
cr_options_defaults(&opt);      /* 64 KiB memtable, WAL fsync on, 10 bits/key */
opt.path = "./data";
cr_db *db = cr_db_open_opts(&opt);
/* ... */
cr_db_close(db);                /* flushes pending writes */
```

`cr_db_open(path)` is a convenience wrapper around the defaults. `cr_db_last_error`
returns a description of the most recent failure on a handle; it is not
thread-safe, so use one handle per thread.

## Data operations

- `cr_db_put(db, key, value)` — append to the WAL, then insert into the memtable.
- `cr_db_get(db, key, &out, &len)` — return an owned copy, or `CR_NOT_FOUND`.
- `cr_db_delete(db, key)` — write a tombstone.
- `cr_db_flush(db)` — force the memtable into a new SSTable and retire the WAL.
- `cr_db_compact(db)` — merge all tables into one, dropping obsolete versions
  and tombstones. The replacement is validated before old files are removed.
- `cr_db_count(db)` — number of live keys.

## Iteration

`cr_iter_new(db)` and `cr_iter_prefix(db, prefix)` return an iterator over a
**snapshot** of live keys in sorted order. Keys and values from `cr_iter_next`
borrow from that snapshot; they stay valid until `cr_iter_free` and are not
affected by later writes.

```c
cr_iter *it = cr_iter_new(db);
cr_slice key, value;
while (cr_iter_next(it, &key, &value)) {
    /* use key.data[0..key.len) and value.data[0..value.len) */
}
cr_iter_free(it);
```

## Durability and integrity

- `cr_db_sync(db)` — fsync the WAL without flushing the memtable.
- `cr_db_verify(db, &report)` — re-read every table, validate CRC and index
  bounds, and return a textual report that the caller must `free`.
- `cr_sst_open(path)` performs the same validation whenever a table is loaded.

## Backup and diagnostics

- `cr_db_backup(db, dest)` — copy all tables and the WAL into a directory that
  can be opened as a standalone database.
- `cr_db_estimate_size(db)` — sum of on-disk bytes for tables and the WAL.

## Configuration

`cr_config_load(path, &cfg)` reads `key=value` lines, ignoring blank lines and
`#` comments. `cr_config_get`, `cr_config_get_int` and `cr_config_get_bool`
provide typed access with caller-supplied fallbacks. Call `cr_config_free`.

The `ckv` CLI understands `memtable_limit`, `sync_wal` and
`bloom_bits_per_key` from its `--config` file; see `config/default.conf`.
