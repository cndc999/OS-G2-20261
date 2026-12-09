# Các dòng lỗi: myshell phải báo lỗi rồi chạy tiếp, không được sập hay treo.
# compare.sh kiểm tra dòng cuối của output là CON-SONG và không có chữ Done.
| ls
ls |
echo "abc
ls & pwd
> file
echo "a`b"
echo `abc
ls /khong/co 2> /dev/null
export 1A=2
khong_co_lenh_nay
# jobs chạy trong tiến trình con (pipe) không được báo nhầm job đang chạy là Done
sleep 2 &
jobs | cat
echo CON-SONG
