# crazy

A small, dependency-free, log-structured key/value storage engine written in C11.

> Status: under active development. See `docs/DESIGN.md` for the architecture.

## Goals

- Be easy to embed: a single static library plus one header.
- Stay portable: C11 and POSIX, no third-party dependencies.
- Be durable: writes go through an append-only log before touching an SSTable.
- Be inspectable: the on-disk format is documented and easy to parse.

## Quick start

```sh
make
make test
./build/ckv --help
```

## Layout

| Path        | Purpose                                  |
| ----------- | ---------------------------------------- |
| `include/`  | Public headers                           |
| `src/`      | Library implementation                   |
| `cli/`      | Command line front end                   |
| `tests/`    | Unit and integration tests               |
| `docs/`     | Design and format documentation          |
| `scripts/`  | Benchmarks and maintenance helpers       |

## Installation

`make install` copies the headers and static library to `PREFIX` (default
`/usr/local`). A `crazy.pc` file is provided for `pkg-config`.

## License

MIT. See `LICENSE`.
