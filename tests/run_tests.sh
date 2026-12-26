#!/bin/sh
# Usage: sh tests/run_tests.sh [path-to-kyro]
KYRO=${1:-./kyro}
pass=0
fail=0
for test in tests/*.ky; do
    expected="${test%.ky}.out"
    actual=$("$KYRO" "$test" 2>&1 | tr -d '\r')
    if [ "$actual" = "$(tr -d '\r' < "$expected")" ]; then
        pass=$((pass + 1))
    else
        fail=$((fail + 1))
        echo "FAIL: $test"
    fi
done
echo "$pass passed, $fail failed"
[ "$fail" -eq 0 ]
