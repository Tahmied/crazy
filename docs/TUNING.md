# Tuning

## `memtable_limit`

Larger memtables mean fewer SSTables and cheaper reads, but more memory and a
longer recovery replay after a crash. The default is 64 KiB. Workloads with
many small values benefit from 256 KiB or more.

## `bloom_bits_per_key`

Ten bits per key with four hash functions yields a false-positive rate around
two percent. Raising it to 16 reduces false positives at the cost of larger
table headers; lowering it below six is rarely worthwhile.

## `sync_wal`

Enabled by default. Disabling it improves throughput but a crash can lose the
last records that were never flushed to stable storage.

## Compaction cadence

Compaction is explicit. Call it when the table count grows past roughly eight,
or on a maintenance schedule. It is safe to run while readers use the same
directory because replacement tables are written before old ones are removed.
