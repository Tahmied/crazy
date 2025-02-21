# Changelog

## 0.2.0 (2023-10-13)

- Full database engine: WAL, memtable, SSTables, iteration and compaction.
- Command line interface with `put`, `get`, `del`, `list`, `stats`, `compact`.
- Configuration file support and API documentation.
- Benchmark target and automated test workflow.

## 0.1.0 (2022-05-20)

- Core containers: vector, hash map, Bloom filter and skip list.
- Utility layer with CRC32 and FNV-1a hashing.

## 0.3.0 (2024-12-27)

- Integrity verification, explicit sync and backup/restore APIs.
- Estimated size reporting and richer diagnostics.
- Prefix iteration, malformed-WAL fuzz corpus and corruption tests.
- Tuning guide, pkg-config metadata and expanded CLI help.

## 0.3.1 (2025-02-21)

- Final documentation refresh, CLI smoke test and timestamp notes.
- No API changes; the test suite is the release gate.
