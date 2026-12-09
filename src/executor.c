/* executor.c — chạy Pipeline: built-in hoặc fork/execvp, nối pipe, redirect, chạy nền. */
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#include "shell.h"

static int apply_redirects(Command *c)
{
    if (c->in) {
        int fd = open(c->in, O_RDONLY);
        if (fd < 0) {
            perror(c->in);
            return -1;
        }
        dup2(fd, 0);
        close(fd);
    }
    if (c->out) {
        int fd = open(c->out, O_WRONLY | O_CREAT | (c->append ? O_APPEND : O_TRUNC), 0644);
        if (fd < 0) {
            perror(c->out);
            return -1;
        }
        dup2(fd, 1);
        close(fd);
    }
    return 0;
}

/* Built-in đơn lẻ chạy ngay trong shell (để cd/export có tác dụng); redirect tạm rồi khôi phục */
static int run_builtin_here(Command *c, builtin_fn fn)
{
    int save_in = dup(0), save_out = dup(1), st = 1;
    if (apply_redirects(c) == 0) st = fn(c->argv);
    fflush(stdout);
    dup2(save_in, 0);
    dup2(save_out, 1);
    close(save_in);
    close(save_out);
    return st;
}

/* Tiến trình con: nối stdin/stdout, redirect, rồi exec. Không bao giờ return. */
static void run_child(Pipeline *pl, int i, int in_fd, int out_fd, int unused_fd, pid_t pgid)
{
    Command *c = &pl->cmds[i];
    if (pl->background) setpgid(0, pgid);  /* nhóm riêng: Ctrl+C không giết job nền */
    signal(SIGINT, SIG_DFL);
    signal(SIGQUIT, SIG_DFL);  /* shell bỏ qua Ctrl+\, lệnh con thì không */
    if (in_fd >= 0) {
        dup2(in_fd, 0);
        close(in_fd);
    } else if (pl->background) {
        int nul = open("/dev/null", O_RDONLY);  /* job nền không đọc bàn phím */
        dup2(nul, 0);
        close(nul);
    }
    if (out_fd >= 0) {
        dup2(out_fd, 1);
        close(out_fd);
        close(unused_fd);
    }
    if (apply_redirects(c) < 0) _exit(1);
    if (!c->argv[0]) _exit(0);

    builtin_fn fn = builtin_find(c->argv[0]);
    if (fn) {
        int st = fn(c->argv);
        fflush(stdout);
        _exit(st);
    }
    execvp(c->argv[0], c->argv);
    if (errno == ENOENT) {
        fprintf(stderr, "myshell: %s: command not found\n", c->argv[0]);
        _exit(127);
    }
    perror(c->argv[0]);
    _exit(126);
}

int execute_pipeline(Pipeline *pl)
{
    int n = pl->ncmds;
    if (n == 1 && !pl->background) {
        if (!pl->cmds[0].argv[0]) return 0;
        builtin_fn fn = builtin_find(pl->cmds[0].argv[0]);
        if (fn) return run_builtin_here(&pl->cmds[0], fn);
    }

    pid_t pids[MAX_CMDS], pgid = 0;
    int prev = -1;  /* đầu đọc của pipe phía trước */
    fflush(stdout);
    for (int i = 0; i < n; i++) {
        int fd[2] = {-1, -1};
        if (i < n - 1 && pipe(fd) < 0) {
            perror("pipe");
            n = i;
            break;
        }
        pid_t pid = fork();
        if (pid < 0) {
            perror("fork");
            if (fd[0] >= 0) {
                close(fd[0]);
                close(fd[1]);
            }
            n = i;
            break;
        }
        if (pid == 0) run_child(pl, i, prev, fd[1], fd[0], pgid);

        if (pl->background) {
            if (!pgid) pgid = pid;
            setpgid(pid, pgid);
        }
        pids[i] = pid;
        if (prev >= 0) close(prev);
        if (fd[1] >= 0) close(fd[1]);
        prev = fd[0];
    }
    if (prev >= 0) close(prev);
    if (n == 0) return 1;

    if (pl->background) {
        int id = jobs_add(pgid, pl->line);
        printf("[%d] %d\n", id, (int)pgid);
        return 0;
    }

    int st = 0;
    for (int i = 0; i < n; i++) {
        int s = 0;
        while (waitpid(pids[i], &s, 0) < 0 && errno == EINTR) {}  /* Ctrl+C: con chết, shell chờ tiếp */
        if (i == n - 1) st = WIFEXITED(s) ? WEXITSTATUS(s) : 128 + WTERMSIG(s);
    }
    return st;
}
