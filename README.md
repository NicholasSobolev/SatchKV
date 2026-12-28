# SatchKV

SatchKV is a small, persistent key-value store written in C++20. It serves reads
from an in-memory hash table and records writes in an append-only log.

## Build and run

You'll need a Unix-like system, CMake 3.20 or newer, a C++20 toolchain with
`<format>` support, and the zlib development headers and library.

```sh
cmake -S . -B build
cmake --build build
./build/satchkv
```

SatchKV opens or creates `satchkv.log` in the current working directory.

```text
> SET city New York
OK
> GET city
New York
> EXIT
```

Run `./build/satchkv` again from the same directory to pick up where you left off.

```text
> GET city
New York
> DELETE city
OK
> GET city
(not found)
> EXIT
```

## Commands

| Command | Behavior |
| --- | --- |
| `SET <key> <value>` | Creates or overwrites a key and prints `OK`. |
| `GET <key>` | Prints the value or `(not found)`. |
| `DELETE <key>` | Removes the key and prints `OK`, or prints `(not found)` if absent. |
| `EXIT` | Closes the session. |

Commands are case-insensitive. Keys are case-sensitive, contain no whitespace,
and can be up to 1 KiB. Values can be up to 1 MiB. The CLI takes the rest of
the line after the key as the value, skipping leading whitespace. Values can
contain spaces without quotes.

## Persistence and recovery

Each successful `SET` or `DELETE` appends a record and calls `fsync` before
the CLI prints `OK`. On startup, SatchKV replays the log to rebuild the hash
table. If the last write was cut short, it trims the incomplete record.
A CRC32 mismatch stops startup. The checksum covers the record header only,
so it cannot detect changes to the key or value bytes.

The live data must fit in memory. The log grows with each write, including
overwrites and deletions. The C++ API exposes `Store::compact()` to rewrite
the log with only the current key-value pairs. The CLI doesn't run compaction.

## Tests

After building, run the test suite from the project root.

```sh
ctest --test-dir build --output-on-failure
```
