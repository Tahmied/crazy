# Design notes

`crazy` is an embedded log-structured key/value store. This document is a
living sketch; sections are added as components land.

## Guiding constraints

1. No third-party dependencies. C11 plus POSIX is enough.
2. The on-disk format must be documented and parseable by hand.
3. Every state-changing operation must survive an abrupt process exit.
4. Public API lives in `include/crazy.h`; internals stay in `src/`.

## Component map (planned)

| Component     | Responsibility                              |
| ------------- | ------------------------------------------- |
| util          | CRC32, hashing, endian helpers              |
| vector        | generic growable array                      |
| hashmap       | open-addressed map used for de-duplication  |
| bloom         | probabilistic set membership                |
| skiplist      | ordered in-memory memtable                  |
| wal           | append-only recovery log                    |
| sstable       | immutable sorted table on disk              |
| db            | orchestration of the above                  |
| cli           | human-facing commands                       |

## Data structures (implemented)

`cr_vector` is a growable array of fixed-size elements used by tests and by
the CLI. `cr_hashmap` is an open-addressed table with linear probing and
tombstones; it is used to de-duplicate keys while merging tables. `cr_bloom`
stores k bit positions derived from FNV-1a double hashing and can answer
"definitely absent" with certainty. `cr_skiplist` is the ordered memtable:
inserts are O(log n) expected, traversal at level zero yields sorted order.

## SSTable lookup path

A lookup first probes the Bloom filter. A negative answer costs a handful of
bit tests and avoids all I/O for keys that are definitely absent. A positive
answer binary-searches the in-memory index (O(log n) comparisons) and returns a
slice pointing into the file buffer. The whole table is read at open time,
which trades memory for predictable latency on spinning disks.

## Durability and recovery

A `put` appends a checksummed record to the WAL and, when `sync_wal` is set,
calls `fsync` before the memtable is touched. If the process dies at this
point, reopening the directory replays every complete WAL record into a fresh
memtable.

Flushing writes a complete SSTable to a temporary file, fsyncs the file and the
directory, renames it into place, then truncates the WAL. Because the rename
happens first, a crash anywhere in the sequence leaves either the old WAL or
the new table - never neither.

Compaction writes one replacement table before unlinking the old ones, so the
database is readable throughout the merge. Tombstones are retained until
compaction, at which point they can be dropped because no older table remains.

### Failure windows

| Moment of failure | State after restart |
| ----------------- | ------------------- |
| During WAL append  | Record replayed if its CRC is intact; torn tail discarded. |
| During flush       | Old WAL still present, so all writes are replayed. |
| After rename       | New table visible; WAL truncation may be pending (harmless duplicates). |
| During compaction  | Old tables remain until the replacement is complete. |

### WAL truncation window

Truncation is intentionally the last step of a flush. If the process stops
between table rename and truncation, replay re-applies records that are already
present in the new table; the merge logic de-duplicates by key so the result is
identical. This is a deliberate trade: replaying extra records is safe,
whereas truncating first could lose acknowledged writes.
