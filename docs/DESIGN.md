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
