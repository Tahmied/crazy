# Contributing

## Style

- C11, four-space indentation, no tabs.
- Public symbols are prefixed `cr_`; internals are `static`.
- Every new public function needs a test and an API documentation entry.

## Workflow

1. Create a topic branch.
2. Run `make test` before opening a pull request.
3. Keep commits focused; explain *why* in the commit body when it is not obvious.

## Testing

The suite uses a tiny assertion framework in `tests/test.h`. Add a `RUN(fn)`
line to `tests/run_tests.c` for each new test.
