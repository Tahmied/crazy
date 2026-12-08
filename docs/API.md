# Public API reference

All functions live in `include/crazy.h`. Slices are borrowed views: the caller
keeps ownership of the underlying bytes. Values returned by `cr_db_get` are
owned by the caller and must be released with `free`.

## Lifecycle

- `cr_options_defaults(cr_options *)` - fill sensible defaults.
- `cr_db_open(const char *path)` - open or create a database directory.
- `cr_db_open_opts(const cr_options *)` - open with explicit options.
- `cr_db_close(cr_db *)` - flush pending writes and release resources.

## Data operations

- `cr_db_put` - insert or replace a key/value pair.
- `cr_db_get` - return an owned copy of a value, or `CR_NOT_FOUND`.
- `cr_db_delete` - write a tombstone for a key.
- `cr_db_flush` - force the memtable into a new SSTable.
- `cr_db_compact` - merge all SSTables, dropping obsolete entries.
- `cr_db_count` - number of live keys.

## Durability control

`cr_db_sync` flushes the WAL file descriptor contents to stable storage.

`cr_db_verify` writes a per-table report that includes the live-key count.

## Backup

`cr_db_backup` copies all tables and the WAL into a destination directory that can be opened as a standalone database.

## Diagnostics

`cr_db_estimate_size` adds up the byte sizes of every SSTable and the WAL.

## Iteration

`cr_iter_new` and `cr_iter_prefix` return an iterator over a stable snapshot of
live keys in sorted order. Slices returned by `cr_iter_next` remain valid until
`cr_iter_free`.

`cr_db_verify` re-reads each table header and CRC, returning a report string that the caller must free.

## Integrity

`cr_sst_open` validates the stored CRC32 and index bounds on every open.
`cr_db_verify` performs the same check explicitly and returns a per-table report.

## Status codes

`CR_OK`, `CR_NOT_FOUND`, `CR_ERR`, `CR_INVALID`, `CR_IO`.

## Configuration

`cr_config_load` reads `key=value` lines from a file, ignoring blank lines and
comments beginning with `#`. `cr_config_get_int` and `cr_config_get_bool`
provide typed access with a caller-supplied fallback.

## Errors

`cr_db_last_error` returns a human-readable description of the most recent
failure on a handle. It is not thread-safe; use one handle per thread.

## Iterator snapshots

An iterator captures a merged snapshot at creation time. Keys and values
returned by `cr_iter_next` borrow from that snapshot: they remain valid until
`cr_iter_free` is called, and writes to the database afterwards do not change
what an existing iterator sees.
