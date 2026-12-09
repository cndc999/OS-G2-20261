# Phân công nhiệm vụ — Đề tài 4: Xây dựng shell (tương tự bash)

Thời hạn: 2 tuần. Việc được chia theo khối lượng code (mỗi người khoảng 200 dòng) và theo
luồng xử lý `parser → expander → executor → builtins/jobs`, nên ai làm phần nấy, ít đụng file của nhau.
Các module chỉ nói chuyện qua `src/shell.hpp` — **muốn sửa `shell.hpp` phải báo cả nhóm**.

| Thành viên | MSSV | Phụ trách | File | Yêu cầu đề bài được giao |
|---|---|---|---|---|
| Nguyễn Trọng Đăng | 202414613 | Parser + quản lý job nền | `src/parser.cpp`, `src/jobs.cpp` | Tách lệnh, nhận diện `\|`, `<`, `>`, `>>`, `&`; bảng job, `jobs`, `fg`, dọn job nền đã xong |
| Nguyễn Đặng Anh Dũng | 202414619 | Expander (ngoặc, biến, wildcard) | `src/expander.cpp` | Ngoặc `'..'`, `".."`, `` `..` ``, wildcard `*` `?`, biến `$VAR`, `$?` |
| Nguyễn Lê Quang Anh | 202414611 | Executor + kiểm thử | `src/executor.cpp`, `samples/`, `tests/` | Chạy lệnh ngoại trú (fork/exec), pipe, redirection, chạy nền `&`; dữ liệu mẫu, `make test` |
| Đàm Thế Anh (nhóm trưởng) | 202414607 | Điều phối + lệnh nội trú + vòng lặp chính + báo cáo | `src/builtins.cpp`, `src/main.cpp`, `Makefile`, `README.md` | `cd`, `pwd`, `echo`, `export`, `unset`, `help`, `exit`; prompt, Ctrl+C/Ctrl+D; báo cáo |

## Việc cụ thể của từng người

### Nguyễn Trọng Đăng — `parser.cpp`, `jobs.cpp`
- Hiểu và trình bày được cách `read_word()` bỏ qua dấu cách nằm trong ngoặc.
- Hiểu bảng job: mỗi job là 1 process group; `jobs_reap()` dùng `waitpid(-pgid, WNOHANG)` để dọn zombie trước mỗi prompt.
- Kiểm thử: lỗi cú pháp `| ls`, `ls |`, `echo "abc`, `ls & pwd`, `> file`; chạy nền `sleep 5 &` → `jobs` → `fg`.
- Viết phần "Parser" và "Job nền" trong báo cáo.

### Nguyễn Đặng Anh Dũng — `expander.cpp`
- Hiểu kỹ 3 loại ngoặc: `'..'` giữ nguyên, `".."` chỉ expand `$` và `` ` ``, không ngoặc thì expand cả wildcard.
- Hiểu cách backtick chạy lệnh con qua `fork` + `pipe` (gọi lại `run_line`).
- Kiểm thử: `echo "*.txt"` (không expand), `echo *.txt`, `echo file?.txt`, `` echo `ls | wc -l` ``, `echo $KHONG_CO x`.
- Viết phần "Expander" trong báo cáo.

### Nguyễn Lê Quang Anh — `executor.cpp`, kiểm thử
- Hiểu: `fork` → `dup2` (pipe/redirect) → `execvp`; cha đóng đầu pipe thừa rồi `waitpid`.
- Hiểu vì sao job nền có process group riêng (`setpgid`): Ctrl+C không giết job nền.
- Giữ `tests/cases.sh` + `make test` (so output với bash), bổ sung case khi các bạn sửa code.
- Kiểm thử: `cat fruits.txt | sort | uniq -c`, `sort < numbers.txt > out.txt`, `ls /khong/co | wc -l`, lệnh không tồn tại.
- Viết phần "Executor" và "Kiểm thử" trong báo cáo.

### Đàm Thế Anh (nhóm trưởng) — `builtins.cpp`, `main.cpp`, `Makefile`, báo cáo
- Nhóm trưởng: theo dõi tiến độ theo lịch bên dưới, review và merge Pull Request vào `main`, nén file và nộp bài.
- Hiểu vì sao `cd`/`export` phải chạy trong tiến trình shell (không fork).
- Hiểu vòng lặp `main.cpp`: prompt → `getline` → `run_line`; Ctrl+C không thoát shell, Ctrl+D thoát.
- Kiểm thử: `cd`, `cd -`, `cd /khong/co`, `pwd`, `echo -n`, `export A=1` rồi `echo $A`, Ctrl+C khi đang `sleep 10`.
- Ghép phần viết của 3 bạn vào `README.md`, chuẩn bị kịch bản demo.

## Lịch 2 tuần

| Thời gian | Việc | Ai |
|---|---|---|
| Ngày 1–2 | Cài Linux/WSL + g++, clone repo, `make` chạy được, đọc `shell.hpp` | Cả nhóm |
| Ngày 3–7 | Mỗi người đọc hiểu, test và sửa lỗi module của mình (branch riêng, PR vào `main`) | Từng người |
| Ngày 8–9 | Tích hợp, `make test` PASS, chạy `tests/demo_background.sh` | Thế Anh + Quang Anh |
| Ngày 10–11 | Mỗi người viết phần báo cáo của mình; Thế Anh ghép vào `README.md` | Cả nhóm |
| Ngày 12–13 | Tập demo: mỗi người demo + giải thích phần của mình | Cả nhóm |
| Ngày 14 | Nén file nộp: code + `samples/` + `README.md` | Thế Anh |

## Quy ước Git
- Branch theo người: `parser-jobs`, `expander`, `executor`, `builtins`.
- Chỉ sửa file mình phụ trách; sửa file người khác thì nhắn người đó review.
- Trước khi tạo PR: `make && make test` phải PASS.
