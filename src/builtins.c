/* builtins.c — lệnh nội trú. Thêm lệnh mới = viết hàm + thêm 1 dòng vào bảng `table`. */
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "shell.h"

extern char **environ;

static int bi_cd(char **argv)
{
    const char *dir = argv[1];
    int print = 0;
    if (!dir) {
        dir = getenv("HOME");
    } else if (!strcmp(dir, "-")) {
        dir = getenv("OLDPWD");
        print = 1;
    }
    if (!dir) {
        fprintf(stderr, "cd: HOME/OLDPWD chưa được đặt\n");
        return 1;
    }
    char old[PATH_MAX], cwd[PATH_MAX];
    if (!getcwd(old, sizeof old)) old[0] = 0;
    if (chdir(dir) < 0) {
        fprintf(stderr, "cd: %s: %s\n", dir, strerror(errno));
        return 1;
    }
    setenv("OLDPWD", old, 1);
    if (getcwd(cwd, sizeof cwd)) {
        setenv("PWD", cwd, 1);
        if (print) printf("%s\n", cwd);
    }
    return 0;
}

static int bi_pwd(char **argv)
{
    (void)argv;
    char cwd[PATH_MAX];
    if (!getcwd(cwd, sizeof cwd)) {
        perror("pwd");
        return 1;
    }
    printf("%s\n", cwd);
    return 0;
}

static int bi_echo(char **argv)
{
    int i = 1, newline = 1;
    if (argv[1] && !strcmp(argv[1], "-n")) {
        newline = 0;
        i++;
    }
    for (; argv[i]; i++) printf("%s%s", argv[i], argv[i + 1] ? " " : "");
    if (newline) putchar('\n');
    return 0;
}

static int bi_exit(char **argv)
{
    int st = last_status;
    if (argv[1]) {
        char *end;
        st = (int)strtol(argv[1], &end, 10);
        if (end == argv[1] || *end) {
            fprintf(stderr, "exit: %s: cần một số\n", argv[1]);
            st = 2;  /* như bash */
        }
    }
    fflush(stdout);
    exit(st);
}

static int bi_export(char **argv)
{
    if (!argv[1]) {
        for (char **e = environ; *e; e++) printf("export %s\n", *e);
        return 0;
    }
    int st = 0;
    for (int i = 1; argv[i]; i++) {
        char *eq = strchr(argv[i], '=');
        if (!eq) continue;  /* `export NAME` không có giá trị: bỏ qua */
        *eq = 0;
        /* tên hợp lệ: chữ cái hoặc _ đứng đầu, sau đó chữ, số, _ (setenv không tự kiểm tra) */
        int ok = (isalpha((unsigned char)argv[i][0]) || argv[i][0] == '_') &&
                 argv[i][strspn(argv[i], "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_")] == 0;
        if (!ok || setenv(argv[i], eq + 1, 1) < 0) {
            fprintf(stderr, "export: '%s': tên không hợp lệ\n", argv[i]);
            st = 1;
        }
        *eq = '=';
    }
    return st;
}

static int bi_unset(char **argv)
{
    for (int i = 1; argv[i]; i++) unsetenv(argv[i]);
    return 0;
}

static int bi_jobs(char **argv)
{
    (void)argv;
    jobs_print();
    return 0;
}

static int bi_fg(char **argv)
{
    int id = argv[1] ? atoi(argv[1] + (argv[1][0] == '%')) : 0;
    return jobs_fg(id);
}

static int bi_help(char **argv);

static const struct {
    const char *name;
    builtin_fn fn;
    const char *usage;
} table[] = {
    {"cd", bi_cd, "cd [thư mục | -]"},
    {"pwd", bi_pwd, "pwd"},
    {"echo", bi_echo, "echo [-n] [chuỗi ...]"},
    {"export", bi_export, "export [TÊN=giá_trị ...]"},
    {"unset", bi_unset, "unset TÊN ..."},
    {"jobs", bi_jobs, "jobs"},
    {"fg", bi_fg, "fg [%số_job]"},
    {"help", bi_help, "help"},
    {"exit", bi_exit, "exit [mã]"},
};

static int bi_help(char **argv)
{
    (void)argv;
    printf("Lệnh nội trú của myshell:\n");
    for (size_t i = 0; i < sizeof table / sizeof table[0]; i++) printf("  %s\n", table[i].usage);
    return 0;
}

builtin_fn builtin_find(const char *name)
{
    for (size_t i = 0; i < sizeof table / sizeof table[0]; i++)
        if (!strcmp(table[i].name, name)) return table[i].fn;
    return NULL;
}
