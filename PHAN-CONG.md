# Phân công nhiệm vụ — Đề tài 4: Xây dựng shell (tương tự bash)

Thời hạn: 2 tuần. Mỗi người **sở hữu 1 giai đoạn** trong luồng xử lý
`parser → expander → executor → builtins/jobs`, nên ai làm phần nấy, ít đụng file của nhau.
Các module chỉ nói chuyện qua `src/shell.h` — **muốn sửa `shell.h` phải báo cả nhóm**.

| Thành viên | MSSV | Phụ trách | File | Yêu cầu đề bài được giao |
|---|---|---|---|---|
| Nguyễn Trọng Đăng | 202414613 | Parser (phân tích cú pháp) | `src/parser.c` | Tách lệnh, nhận diện `\|`, `<`, `>`, `>>`, `&`, không tách nhầm trong ngoặc |
| Nguyễn Đặng Anh Dũng | 202414619 | Expander (ngoặc, biến, wildcard) | `src/expander.c` | Ngoặc `'..'`, `".."`, `` `..` ``, wildcard `*` `?`, biến `$VAR`, `$?` |
| Nguyễn Lê Quang Anh | 202414611 | Executor + Job + tích hợp | `src/executor.c`, `src/jobs.c`, `src/main.c`, `Makefile` | Chạy lệnh ngoại trú (fork/exec), pipe, redirection, chạy nền `&`, Ctrl+C |
| Đàm Thế Anh (nhóm trưởng) | 202414607 | Điều phối nhóm + lệnh nội trú + kiểm thử + báo cáo | `src/builtins.c`, `samples/`, `tests/`, `README.md` | `cd`, `pwd`, `echo`, `export`, `unset`, `jobs`, `fg`, `help`, `exit`; dữ liệu mẫu; báo cáo |

## Việc cụ thể của từng người

### Nguyễn Trọng Đăng — `parser.c`
- Hiểu và trình bày được cách `read_word()` bỏ qua dấu cách nằm trong ngoặc.
- Kiểm thử các lỗi cú pháp: `| ls`, `ls |`, `echo "abc`, `ls & pwd`, `> file`.
- Viết phần "Parser" trong báo cáo + chuẩn bị trả lời câu hỏi khi demo.

### Nguyễn Đặng Anh Dũng — `expander.c`
- Hiểu kỹ 3 loại ngoặc: `'..'` giữ nguyên, `".."` chỉ expand `$` và `` ` ``, không ngoặc thì expand cả wildcard.
- Hiểu cách backtick chạy lệnh con qua `fork` + `pipe` (gọi lại `run_line`).
- Kiểm thử: `echo "*.txt"` (không expand), `echo *.txt`, `echo file?.txt`, `` echo `ls | wc -l` ``, `echo $KHONG_CO x`.
- Viết phần "Expander" trong báo cáo.

### Nguyễn Lê Quang Anh — `executor.c`, `jobs.c`, `main.c`
- Hiểu: `fork` → `dup2` (pipe/redirect) → `execvp`; cha đóng đầu pipe thừa rồi `waitpid`.
- Chạy nền: process group riêng (`setpgid`) để Ctrl+C không giết job nền; `jobs_reap()` dọn zombie trước mỗi prompt.
- Tích hợp các module vào `main.c`, giữ cho `make` và `make test` luôn chạy được trên nhánh `main`.
- Kiểm thử: `cat fruits.txt | sort | uniq -c`, `sort < numbers.txt > out.txt`, `sleep 5 &` + `jobs` + `fg`, Ctrl+C khi đang `sleep 10`.

### Đàm Thế Anh (nhóm trưởng) — `builtins.c`, kiểm thử, báo cáo
- Nhóm trưởng: theo dõi tiến độ theo lịch bên dưới, review và merge Pull Request vào `main`, nén file và nộp bài.
- Giữ module nhẹ nhất (`builtins.c`) để có thời gian điều phối.
- Hiểu vì sao `cd`/`export` phải chạy trong tiến trình shell (không fork).
- Kiểm thử: `cd`, `cd -`, `cd /khong/co`, `pwd`, `echo -n`, `export A=1` rồi `echo $A`.
- Chạy `make test` (so output myshell với bash), bổ sung case vào `tests/cases.sh`.
- Tổng hợp báo cáo `README.md` từ phần viết của 3 bạn, chuẩn bị kịch bản demo.

## Lịch 2 tuần

| Thời gian | Việc | Ai |
|---|---|---|
| Ngày 1–2 | Cài Linux/WSL + gcc, clone repo, `make` chạy được, đọc `shell.h` | Cả nhóm |
| Ngày 3–7 | Mỗi người đọc hiểu, test và sửa lỗi module của mình (branch riêng, PR vào `main`) | Từng người |
| Ngày 8–9 | Tích hợp, `make test` PASS, chạy `tests/demo_background.sh` | Quang Anh + Thế Anh |
| Ngày 10–11 | Mỗi người viết phần báo cáo của mình; Thế Anh ghép vào `README.md` | Cả nhóm |
| Ngày 12–13 | Tập demo: mỗi người demo + giải thích phần của mình | Cả nhóm |
| Ngày 14 | Nén file nộp: code + `samples/` + `README.md` | Thế Anh |

## Quy ước Git
- Branch theo module: `parser`, `expander`, `executor`, `builtins`.
- Chỉ sửa file mình phụ trách; sửa file người khác thì nhắn người đó review.
- Trước khi tạo PR: `make && make test` phải PASS.
