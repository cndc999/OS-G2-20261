/* main.c — vòng lặp REPL: in prompt -> đọc dòng -> parse -> expand -> execute.
 * ./myshell          : chế độ tương tác
 * ./myshell file.sh  : chạy từng dòng trong file */
#include <errno.h>
#include <limits.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "shell.h"

int last_status = 0;

int run_line(const char *line)
{
    Pipeline pl;
    if (parse_line(line, &pl) < 0) return last_status = 2;
    if (pl.ncmds > 0) last_status = expand_pipeline(&pl) < 0 ? 1 : execute_pipeline(&pl);
    pipeline_free(&pl);
    return last_status;
}

static void on_sigint(int sig)
{
    (void)sig;
    write(STDOUT_FILENO, "\n", 1);
}

int main(int argc, char **argv)
{
    FILE *in = stdin;
    if (argc > 1 && !(in = fopen(argv[1], "r"))) {
        perror(argv[1]);
        return 1;
    }
    int interactive = in == stdin && isatty(STDIN_FILENO);

    /* Chỉ ở chế độ tương tác. Khi chạy script, Ctrl+C dừng cả script như bash. */
    if (interactive) {
        /* Ctrl+C không giết shell. Không dùng SA_RESTART để getline bị ngắt -> in lại prompt.
         * Handler tự reset về mặc định khi tiến trình con exec. */
        struct sigaction sa;
        memset(&sa, 0, sizeof sa);
        sa.sa_handler = on_sigint;
        sigaction(SIGINT, &sa, NULL);
        signal(SIGQUIT, SIG_IGN);  /* Ctrl+\ không giết shell; run_child đặt lại mặc định */
        /* shortcut: chưa có job control nên Ctrl+Z bị bỏ qua, lệnh con cũng thừa hưởng;
         * muốn có Ctrl+Z/bg thì phải chờ bằng WUNTRACED và quản lý job bị dừng. */
        signal(SIGTSTP, SIG_IGN);
    }

    char *line = NULL;
    size_t cap = 0;
    for (;;) {
        jobs_reap();
        if (interactive) {
            char cwd[PATH_MAX];
            printf("myshell:%s$ ", getcwd(cwd, sizeof cwd) ? cwd : "?");
            fflush(stdout);
        }
        errno = 0;
        if (getline(&line, &cap, in) < 0) {
            if (errno == EINTR) {
                clearerr(in);
                continue;
            }
            break;  /* EOF (Ctrl+D) */
        }
        line[strcspn(line, "\r\n")] = 0;
        run_line(line);
    }
    if (interactive) printf("exit\n");
    free(line);
    return last_status;
}
