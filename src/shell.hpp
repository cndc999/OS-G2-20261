/* shell.hpp — struct dùng chung + giao diện giữa các module.
 * Luồng: parser -> expander -> executor (-> builtins / jobs). */
#pragma once

#include <optional>
#include <string>
#include <vector>
#include <sys/types.h>

using Args = std::vector<std::string>;

struct Command {
    Args words;                       /* từ THÔ từ parser, còn nguyên ' " ` để expander xử lý */
    Args argv;                        /* sau expander: sẵn sàng cho execvp */
    std::optional<std::string> in;    /* file redirect < (không có thì rỗng) */
    std::optional<std::string> out;   /* file redirect > hoặc >> */
    bool append = false;              /* true nếu là >> */
};

struct Pipeline {
    std::vector<Command> cmds;        /* cmd1 | cmd2 | ... */
    bool background = false;          /* true nếu có & ở cuối dòng */
    std::string line;                 /* dòng lệnh gốc, để in trong `jobs` */
};

extern int last_status;               /* exit status của lệnh cuối, dùng cho $? */

/* main.cpp — Thành viên 4 */
int run_line(const std::string &line);              /* parse + expand + execute 1 dòng */

/* parser.cpp — Thành viên 1 */
bool parse_line(const std::string &line, Pipeline &pl);   /* false = lỗi cú pháp */

/* expander.cpp — Thành viên 2 */
bool expand_pipeline(Pipeline &pl);                 /* false = lỗi */

/* executor.cpp — Thành viên 3 */
int execute_pipeline(Pipeline &pl);                 /* trả về exit status */

/* jobs.cpp — Thành viên 1 */
int  jobs_add(pid_t pgid, const std::string &cmd);  /* trả về số thứ tự job */
void jobs_reap();                                   /* dọn job nền đã xong, in "Done" */
void jobs_print();
int  jobs_fg(int id);                               /* id = 0: job mới nhất */

/* builtins.cpp — Thành viên 4 */
using Builtin = int (*)(const Args &argv);
Builtin builtin_find(const std::string &name);      /* nullptr nếu không phải lệnh nội trú */
