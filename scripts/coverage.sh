#!/bin/sh
# Simple gcov-based coverage run. Override BUILD to keep it separate.
set -eu
BUILD="${BUILD:-build-cov}"
make clean >/dev/null
make BUILD="$BUILD" CFLAGS="-std=c11 -O0 -g --coverage -Wall -Wextra" test
find "$BUILD" -name '*.gcda' -print
echo "gcov files can be generated with: gcov $BUILD/*.gcda"
