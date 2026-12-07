#!/bin/sh
# Chạy tests/cases.sh bằng bash và myshell, output phải giống hệt nhau.
cd "$(dirname "$0")/../samples" || exit 1
bash ../tests/cases.sh > /tmp/myshell_expected.txt 2>&1
../myshell ../tests/cases.sh > /tmp/myshell_actual.txt 2>&1
if diff /tmp/myshell_expected.txt /tmp/myshell_actual.txt; then
    echo "PASS: output của myshell giống bash"
else
    echo "FAIL: xem khác biệt ở trên (< bash, > myshell)"
    exit 1
fi
