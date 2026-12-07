/* shell.h — struct dùng chung + giao diện giữa các module.
 * Luồng: parser -> expander -> executor (-> builtins / jobs). */
#ifndef SHELL_H
#define SHELL_H

#include <sys/types.h>

#define MAX_WORDS 256
#define MAX_CMDS  32

typedef struct {
    char *words[MAX_WORDS];  /* từ THÔ từ parser, còn nguyên ' " ` để expander xử lý */
    int nwords;
    char **argv;             /* sau expander: sẵn sàng cho execvp, kết thúc bằng NULL */
    char *in, *out;          /* file redirect < và > / >> (NULL nếu không có) */
    int append;              /* 1 nếu là >> */
} Command;

typedef struct {
    Command cmds[MAX_CMDS];  /* cmd1 | cmd2 | ... */
    int ncmds;
    int background;          /* 1 nếu có & ở cuối dòng */
    char *line;              /* dòng lệnh gốc, để in trong `jobs` */
} Pipeline;

extern int last_status;      /* exit status của lệnh cuối, dùng cho $? */

/* main.c — Thành viên 4 */
int run_line(const char *line);              /* parse + expand + execute 1 dòng */

/* parser.c — Thành viên 1 */
int  parse_line(const char *line, Pipeline *pl);   /* 0 = ok, -1 = lỗi cú pháp */
void pipeline_free(Pipeline *pl);

/* expander.c — Thành viên 2 */
int expand_pipeline(Pipeline *pl);           /* 0 = ok, -1 = lỗi */

/* executor.c — Thành viên 3 */
int execute_pipeline(Pipeline *pl);          /* trả về exit status */

/* jobs.c — Thành viên 1 */
int  jobs_add(pid_t pgid, const char *cmd);  /* trả về số thứ tự job */
void jobs_reap(void);                        /* dọn job nền đã xong, in "Done" */
void jobs_print(void);
int  jobs_fg(int id);                        /* id = 0: job mới nhất */

/* builtins.c — Thành viên 4 */
typedef int (*builtin_fn)(char **argv);
builtin_fn builtin_find(const char *name);   /* NULL nếu không phải lệnh nội trú */

#endif
