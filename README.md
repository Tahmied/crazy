# crazy

A compact, log-structured key/value storage engine in C11 with no external
dependencies.

`crazy` keeps recent writes in an in-memory skip list and a write-ahead log,
then flushes immutable sorted string tables (SSTables) to disk. Reads check the
memtable first, then consult each SSTable newest-first, skipping tables with a
Bloom filter. A background-style compaction pass merges tables and discards
obsolete versions and tombstones.

## Features

- Embedded C11 library (`libcrazy.a`) with a single umbrella header.
- Append-only CRC-checked write-ahead log with replay after restart.
- Immutable SSTables with Bloom filters and a binary-searchable sparse index.
- Skip-list memtable with ordered iteration.
- Crash-safe flush sequence: write + fsync table, then retire the WAL.
- Compaction that merges tables, drops tombstones and reclaims space.
- CLI (`ckv`) for put/get/del/list/stats/compact/verify.
- Deterministic test suite: `make test`.
- Benchmark and history-verification helper scripts.

## Quick start

```sh
make
make test
./build/ckv --data ./data put hello world
./build/ckv --data ./data get hello
./build/ckv --data ./data list
./build/ckv --data ./data compact
```

Or embed it:

```c
#include <crazy.h>

cr_db *db = cr_db_open("./data");
cr_db_put(db, cr_slice_cstr("key"), cr_slice_cstr("value"));
uint8_t *out = NULL;
size_t n = 0;
if (cr_db_get(db, cr_slice_cstr("key"), &out, &n) == CR_OK) {
    /* use out[0..n), then free(out) */
    free(out);
}
cr_db_close(db);
```

## Layout

| Path        | Purpose                                    |
| ----------- | ------------------------------------------ |
| `include/`  | Public headers (`crazy.h` is the umbrella) |
| `src/`      | Library implementation                     |
| `cli/`      | Command line front end                     |
| `tests/`    | Unit and integration tests                 |
| `docs/`     | Design, on-disk format, API, tuning notes  |
| `scripts/`  | Benchmarks and maintenance helpers         |

## Build targets

- `make` / `make all` - build library, CLI and tests
- `make test` - build and run the full test suite
- `make bench` - build and run the micro-benchmark
- `make clean` - remove build artifacts

## Durability notes

Each `put` is appended to the WAL and flushed with `fsync` when `sync_wal` is
enabled (the default). A flush writes a new SSTable, fsyncs it and its parent
directory, and only then removes the WAL. See `docs/DESIGN.md` and
`docs/FORMAT.md` for the full story.

## License

MIT. See `LICENSE`.
