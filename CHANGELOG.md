# Changelog

## 0.3.2 (2026-12-08)

- Removed 5,157 generated filler files (daily notes, examples, vector dumps,
  coverage list) and their test harness; the tree now contains only project
  source, documentation, configuration and tests.
- Made compaction atomic: the replacement table is validated and its bookkeeping
  allocated before old tables are retired.
- Hardened SSTable opening with length and index-bounds checks, and cleaned up
  temporary files on failed writes.
- Fixed WAL replay to open the log read-write so a corrupt or torn tail is
  actually truncated instead of silently left in place.
- Removed unused options from the public API and fixed a config-load leak and
  malformed CLI help text.
- Added API-contract, WAL-only recovery and integrity-report regression tests.
- Rewrote the README and expanded CI to run tests, smoke and fuzz checks.

## 0.3.1 (2025-02-21)

- Final documentation refresh, CLI smoke test and timestamp notes.
- No API changes; the test suite is the release gate.

## 0.3.0 (2024-12-27)

- Integrity verification, explicit sync and backup/restore APIs.
- Estimated size reporting and richer diagnostics.
- Prefix iteration, malformed-WAL fuzz corpus and corruption tests.
- Tuning guide, pkg-config metadata and expanded CLI help.

## 0.2.0 (2023-10-13)

- Full database engine: WAL, memtable, SSTables, iteration and compaction.
- Command line interface with `put`, `get`, `del`, `list`, `stats`, `compact`.
- Configuration file support and API documentation.
- Benchmark target and automated test workflow.

## 0.1.0 (2022-05-20)

- Core containers: vector, hash map, Bloom filter and skip list.
- Utility layer with CRC32 and FNV-1a hashing.
