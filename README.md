# MyShell — Báo cáo tóm tắt

**Đề tài 4:** Xây dựng ứng dụng shell (tương tự bash) — ngôn ngữ C++ (C++17), chạy trên Linux.

## 1. Các chức năng

| Chức năng | Ví dụ |
|---|---|
| Lệnh ngoại trú (tìm trong `PATH` bằng `execvp`) | `ls -l`, `sort numbers.txt` |
| Lệnh nội trú | `cd`, `cd -`, `cd` (về HOME), `pwd`, `echo [-n]`, `export`, `unset`, `jobs`, `fg`, `help`, `exit` |
| Redirection | `sort < numbers.txt > out.txt`, `echo them >> out.txt` |
| Pipe (nhiều lệnh) | `cat fruits.txt \| sort \| uniq -c` |
| Chạy nền `&` | `sleep 5 &` → in `[1] <pid>`; khi xong in `[1]+ Done ...`; `jobs`, `fg %1` |
| Ngoặc đơn `'..'` | `echo '$HOME *'` → in nguyên văn |
| Ngoặc kép `".."` | `echo "Home: $HOME"` → expand biến, không expand wildcard |
| Backtick `` `..` `` | ``echo So file: `ls \| wc -l` ``, ``cat `ls file*.txt` `` (kết quả được tách thành nhiều đối số) |
| Wildcard `*`, `?`, `[..]` | `ls *.txt`, `echo file?.txt` |
| Biến môi trường | `$HOME`, `${HOME}`, `$?` (mã thoát lệnh trước), `~` và `~/...`; `$F` không trong ngoặc được tách theo dấu cách như bash, `"$F"` giữ nguyên 1 đối số |
| Ký tự thoát, comment | `echo \$HOME`, `# chú thích` |
| Ctrl+C / Ctrl+D | Ctrl+C huỷ lệnh đang chạy, không thoát shell; Ctrl+D thoát. Ctrl+\ và Ctrl+Z không làm shell chết/dừng |
| Chạy script | `./myshell file.sh` chạy lần lượt từng dòng; Ctrl+C dừng cả script (như bash) |

### Kiến trúc

```
dòng lệnh → parser.cpp → expander.cpp → executor.cpp ─┬→ builtins.cpp (chạy trong shell)
            (tách từ,    (bỏ ngoặc,     (fork/exec,   │
             | < > &)    $VAR, `..`,    pipe, dup2)   └→ jobs.cpp (job nền)
                         glob *?, ~)
```
Các module chỉ phụ thuộc nhau qua `src/shell.hpp` (struct `Command`, `Pipeline`).

## 2. Mức độ hoàn thiện

**Đã hoàn thành toàn bộ yêu cầu đề bài**: lệnh nội trú/ngoại trú, redirection, pipe, chạy nền `&`,
các lệnh `cd`, `pwd`, `echo`,..., ba loại ngoặc và wildcard `*` `?`.

Kiểm thử: `make test` chạy `tests/cases.sh` bằng cả `bash` và `myshell` rồi so sánh output, sau đó chạy
`tests/errors.sh` (các dòng lỗi cú pháp, ngoặc chưa đóng...) để chắc myshell báo lỗi và chạy tiếp, không sập.

**Hạn chế (chưa làm):**
- Chưa có `;`, `&&`, `||`, `<<` (here-doc), gán biến dạng `A=1` (dùng `export A=1`).
- Chưa có redirect theo số fd (`2>`, `2>&1`): myshell báo "chưa hỗ trợ" thay vì chạy sai.
- `&` chỉ được đứng cuối dòng: `a & b` bị báo lỗi cú pháp (bash chạy `a` ở nền rồi chạy `b`).
- Chưa có `~user` (chỉ có `~` và `~/...`).
- Tách từ chỉ theo dấu cách, tab, xuống dòng (chưa đọc biến `IFS`).
- Chưa có Ctrl+Z / `bg` (dừng và tiếp tục job): Ctrl+Z bị bỏ qua. Chưa có lịch sử lệnh và tự hoàn thành bằng phím Tab.
- `fg` chỉ chờ job kết thúc; job nền đọc stdin từ `/dev/null`.

## 3. Phân công nhiệm vụ

| Thành viên | MSSV | Nhiệm vụ |
|---|---|---|
| Nguyễn Trọng Đăng | 202414613 | `parser.cpp`: tách lệnh, nhận diện ngoặc, `\|`, `<`, `>`, `>>`, `&`, báo lỗi cú pháp; `jobs.cpp`: bảng job nền, `jobs`, `fg` |
| Nguyễn Đặng Anh Dũng | 202414619 | `expander.cpp`: ngoặc `'..'` `".."` `` `..` ``, biến `$VAR` `$?`, wildcard |
| Nguyễn Lê Quang Anh | 202414611 | `executor.cpp`: fork/exec, pipe, redirect, chạy nền; dữ liệu mẫu, kiểm thử (`make test`) |
| Đàm Thế Anh (nhóm trưởng) | 202414607 | `builtins.cpp`: các lệnh nội trú; `main.cpp`: vòng lặp chính, Ctrl+C/Ctrl+D; điều phối nhóm, review/merge code, tổng hợp báo cáo |

Chi tiết: xem `PHAN-CONG.md`.

## 4. Hướng dẫn cài đặt, dịch và sử dụng

### Yêu cầu
Linux (Ubuntu, Debian, ...) hoặc WSL trên Windows, có `g++` và `make`:
```sh
sudo apt install build-essential
```
> Trên Windows: mở PowerShell quyền Admin, chạy `wsl --install`, khởi động lại máy, rồi làm các bước dưới trong Ubuntu.

### Dịch
```sh
cd myshell
make            # tạo file chạy ./myshell
make test       # so sánh output với bash, in PASS nếu đúng
make clean      # xoá file đã dịch
```

### Sử dụng
```sh
./myshell                          # chế độ tương tác
./myshell tests/demo_background.sh # chạy script demo chạy nền
```
Ví dụ một phiên làm việc (dùng dữ liệu mẫu trong `samples/`):
```
myshell:/home/u/myshell$ cd samples
myshell:/home/u/myshell/samples$ ls *.txt
file1.txt  file2.txt  fruits.txt  numbers.txt
myshell:/home/u/myshell/samples$ cat fruits.txt | sort | uniq -c > dem.txt
myshell:/home/u/myshell/samples$ cat < dem.txt
      2 cam
      1 chuoi
      3 tao
      1 xoai
myshell:/home/u/myshell/samples$ echo '$HOME' "$HOME" `pwd`
$HOME /home/u /home/u/myshell/samples
myshell:/home/u/myshell/samples$ sleep 3 &
[1] 12345
myshell:/home/u/myshell/samples$ jobs
[1]  Running		sleep 3 &
myshell:/home/u/myshell/samples$ exit
```

### Cấu trúc thư mục
```
myshell/
├── src/         mã nguồn (shell.hpp, main.cpp, parser.cpp, expander.cpp, executor.cpp, jobs.cpp, builtins.cpp)
├── samples/     dữ liệu mẫu (file1.txt, file2.txt, fruits.txt, numbers.txt, notes.log)
├── tests/       cases.sh, errors.sh, compare.sh (make test), demo_background.sh
├── Makefile
├── README.md    báo cáo này
└── PHAN-CONG.md phân công chi tiết + lịch 2 tuần
```
