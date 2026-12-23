#!/bin/sh
# Regression tests for sample_stats.c mean calculation.
# Usage: sh tests/test_sample_stats.sh
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
BIN=${TMPDIR:-/tmp}/sample_stats_test_bin
trap 'rm -f "$BIN"' EXIT

cc -std=c11 -Wall -Wextra -Werror "$ROOT/sample_stats.c" -o "$BIN"

check() {
    expected=$1
    shift
    actual=$("$BIN" "$@")
    if [ "$actual" != "$expected" ]; then
        printf 'FAIL: %s\n  expected: %s\n  actual:   %s\n' "$*" "$expected" "$actual" >&2
        exit 1
    fi
}

# Positive and negative fractional means (issue regression cases).
check 'count=2 min=-1 max=2 mean=0.50' -1 2
check 'count=2 min=-2 max=1 mean=-0.50' -2 1
check 'count=3 min=-2 max=2 mean=0.33' -2 1 2
check 'count=3 min=-2 max=1 mean=-1.00' -2 -2 1

# Integer means remain exact.
check 'count=3 min=-2 max=2 mean=0.00' -2 0 2
check 'count=1 min=0 max=0 mean=0.00' 0
check 'count=4 min=-1000000 max=1000000 mean=-500000.00' -1000000 -1000000 -1000000 1000000

# Invalid input still exits nonzero with a clear message.
if "$BIN" 1000001 >/dev/null 2>&1; then
    echo 'FAIL: out-of-range input was accepted' >&2
    exit 1
fi

echo 'All sample_stats tests passed.'
