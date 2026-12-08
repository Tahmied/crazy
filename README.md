# crazy

A small, embeddable **log-structured key/value storage engine** written in C11.
It has no third-party dependencies and builds to a single static library plus
one umbrella header.

`crazy` is a teaching and testing codebase: it implements the core ideas used
by production LSM stores — a write-ahead log, an in-memory memtable, immutable
sorted tables, Bloom filters and compaction — in a few thousand lines of
readable C. It is also the subject of a historical Git-timestamp experiment;
see [Repository history](#repository-history) below.

## Purpose

- Demonstrate a complete, durable storage path in approachable code.
- Provide a compact C library that can be embedded in another program.
- Serve as a stable fixture for testing Git author/committer timestamps and
  GitHub's contribution calendar.

## Technologies

| Layer | Choice |
| --- | --- |
| Language | C11 (POSIX: `open`, `fsync`, `dirent`) |
| Build | GNU Make, `clang`/`gcc`, `ar` |
| Testing | Custom C assertion harness (`tests/test.h`) |
| Tooling | Python 3 helpers, shell scripts, pkg-config |
| CI | GitHub Actions (Ubuntu) |

No external libraries, package managers or code generators are required.

## Features

- **Write-ahead log** — length-prefixed, CRC-32 checked records; replay on open
  with torn-tail truncation.
- **Memtable** — deterministic skip list with ordered traversal.
- **SSTables** — immutable sorted files with a Bloom filter, a binary-searched
  sparse index and a whole-file CRC.
- **Durability** — WAL fsync before memtable insertion; table fsync, rename and
  parent-directory fsync before the WAL is retired.
- **Reads** — newest version wins; memtable first, then tables newest-first.
- **Iteration** — snapshot-based full or prefix scans in sorted key order.
- **Compaction** — merges tables, drops tombstones, and validates the
  replacement before retiring the old files.
- **Operations** — explicit flush, sync, verify, backup/restore and size
  estimation.
- **CLI** — `ckv` for everyday use and debugging.
- **Tests** — unit, integration, stress, corruption and fuzz-style coverage.

## Architecture

```
write ──> WAL (fsync) ──> memtable (skip list)
                              │
                              │ flush when threshold reached
                              v
                        SSTable N.sst  (Bloom + index + data)
                              │
                              │ compaction merges sorted runs
                              v
                         single compacted SSTable
```

Reads consult the memtable first, then SSTables from newest to oldest. The
Bloom filter rejects keys that are definitely absent before the index is
searched. Full details are in `docs/DESIGN.md` and `docs/FORMAT.md`.

## Installation

Requirements: a C11 compiler, `make` and a POSIX system (macOS or Linux).

```sh
git clone https://github.com/Tahmied/crazy.git
cd crazy
make
make test
```

`make install PREFIX=/usr/local` copies the headers and `libcrazy.a`. Remove
them again with `make uninstall PREFIX=/usr/local`. A `crazy.pc` file is
provided for `pkg-config`.

## Usage

Command line:

```sh
./build/ckv --data ./data put hello world
./build/ckv --data ./data get hello
./build/ckv --data ./data list
./build/ckv --data ./data stats
./build/ckv --data ./data verify
./build/ckv --data ./data compact
./build/ckv --config config/default.conf --data ./data put key value
./build/ckv --help
```

Embedded C:

```c
#include <crazy.h>
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    cr_db *db = cr_db_open("./data");
    if (!db) return 1;

    cr_db_put(db, cr_slice_cstr("key"), cr_slice_cstr("value"));

    uint8_t *value = NULL;
    size_t len = 0;
    if (cr_db_get(db, cr_slice_cstr("key"), &value, &len) == CR_OK) {
        fwrite(value, 1, len, stdout);
        free(value);                 /* get() returns an owned copy */
    }

    cr_iter *it = cr_iter_new(db);
    cr_slice k, v;
    while (cr_iter_next(it, &k, &v)) {
        /* k and v borrow from the iterator snapshot */
    }
    cr_iter_free(it);
    cr_db_close(db);                 /* flushes pending writes */
    return 0;
}
```

Compile against the library:

```sh
cc -std=c11 -Iinclude demo.c build/libcrazy.a -o demo
```

## Build targets

| Target | Action |
| --- | --- |
| `make` / `make all` | library, CLI and test binary |
| `make test` | build and run the C test suite |
| `make bench` | throughput micro-benchmark |
| `make check` | tests plus CLI smoke test and WAL fuzz corpus |
| `make clean` | remove build artifacts |

## Testing and CI

`tests/test.h` provides a tiny `CHECK`/`RUN` harness. Every test function is
registered in `tests/run_tests.c`. The suite covers containers, the WAL and
SSTable formats, crash recovery, compaction stress, large values, corruption
rejection and configuration parsing.

GitHub Actions runs the build, test suite, smoke test and fuzz corpus on every
push and pull request (`.github/workflows/test.yml`).

## Project layout

| Path | Purpose |
| --- | --- |
| `include/` | Public headers; `crazy.h` is the umbrella |
| `src/` | Library implementation and benchmark |
| `cli/` | `ckv` command line front end |
| `tests/` | Unit, integration and stress tests |
| `docs/` | Design, format, API and tuning notes |
| `config/` | Example configuration |
| `scripts/` | Fuzz, smoke, coverage and history helpers |

## Repository history

The early commit history was generated with historical author and committer
dates to exercise Git timestamp behaviour and GitHub's contribution calendar.
Those commits are preserved unchanged. `docs/TIMESTAMPS.md` explains the
experiment and `scripts/verify_history.py` inspects the dates. New work uses
normal creation dates.

## License

MIT. See `LICENSE`.
