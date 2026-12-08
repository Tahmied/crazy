# Contributing

## Style

- C11, four-space indentation, no tabs.
- Public symbols are prefixed `cr_`; internals are `static`.
- Every new public function needs a test and an API documentation entry.

## Workflow

1. Create a topic branch.
2. Run `make check` (tests, CLI smoke test and WAL fuzz corpus) before opening a
   pull request.
3. Keep commits focused; explain *why* in the commit body when it is not obvious.
4. Use the current date for new commits; do not backdate work.

## Testing

The suite uses a tiny assertion framework in `tests/test.h`. Add a `RUN(fn)`
line to `tests/run_tests.c` for each new test. Prefer tests that exercise real
behaviour (recovery, corruption, persistence) over generated data dumps.
