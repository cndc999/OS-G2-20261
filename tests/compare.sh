#!/bin/sh
# 1) Chạy tests/cases.sh bằng bash và myshell, output phải giống hệt nhau.
# 2) Chạy tests/errors.sh (các dòng lỗi) bằng myshell: phải chạy hết, không sập, không treo.
# timeout + head -c: myshell treo hay lặp vô hạn thì test FAIL thay vì treo và làm đầy /tmp.
cd "$(dirname "$0")/../samples" || exit 1
fail=0

bash ../tests/cases.sh > /tmp/myshell_expected.txt 2>&1
timeout 10 ../myshell ../tests/cases.sh 2>&1 | head -c 100000 > /tmp/myshell_actual.txt
if diff /tmp/myshell_expected.txt /tmp/myshell_actual.txt; then
    echo "PASS: output của myshell giống bash"
else
    echo "FAIL: xem khác biệt ở trên (< bash, > myshell)"
    fail=1
fi

out=$(timeout 10 ../myshell ../tests/errors.sh 2>&1 | head -c 100000)
if [ "$(printf '%s\n' "$out" | tail -n 1)" = "CON-SONG" ] && ! printf '%s\n' "$out" | grep -q Done; then
    echo "PASS: myshell báo lỗi và chạy tiếp ở mọi dòng lỗi"
else
    printf '%s\n' "$out"
    echo "FAIL: myshell sập, treo hoặc in sai ở tests/errors.sh (dòng cuối phải là CON-SONG, không có Done)"
    fail=1
fi
exit $fail
