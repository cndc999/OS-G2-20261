# Demo chạy nền: ./myshell tests/demo_background.sh
sleep 2 &
echo "sleep đang chạy nền, shell vẫn nhận lệnh"
jobs
fg
echo "fg xong, job nền đã kết thúc"
sleep 1 | cat &
sleep 2
echo "lệnh tiếp theo"
