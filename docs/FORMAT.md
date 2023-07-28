# On-disk formats

All integers are little-endian. Both formats are versioned so the reader can
refuse data it does not understand.

## Write-ahead log (`*.wal`)

A sequence of records with no file header:

```
u32 magic  = 0x5245434B ("RECK")
u32 key_len
u32 val_len          (0xFFFFFFFF marks a tombstone)
u32 crc32            (over key bytes followed by value bytes)
u8  key[key_len]
u8  value[val_len]   (absent for tombstones)
```

Replay stops at the first short, malformed or checksum-mismatched record. The
writer always appends; truncation happens only after a successful memtable
flush.

## Sorted string table (`*.sst`)

```
0..7    magic "CRZYSST\0"
8..11   version (u32, currently 1)
12..15  entry count (u32)
16..19  index bytes (u32)
20..23  data bytes (u32)
24..27  bloom bit count (u32)
28..31  bloom byte count (u32)
32..35  crc32 of bytes [36, end)
36..    bloom bit array
then    index: count * {u32 key_off, key_len, val_off, val_len}
then    data:  key and value bytes referenced by the index
```

Offsets in the index are relative to the start of the data region. A value
length of `0xFFFFFFFF` marks a tombstone; such entries carry only the key
bytes. The index is sorted by key so lookups binary-search it. The Bloom
filter is consulted first and can reject absent keys without touching the
index.

## Bloom density

The writer allocates `ceil(8 * (n * bits_per_key + 64) / 8)` bits. With the
default of 10 bits per key and four hash functions the false-positive rate
stays below two percent for typical table sizes.
