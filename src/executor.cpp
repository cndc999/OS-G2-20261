/* executor.cpp — chạy Pipeline: built-in hoặc fork/execvp, nối pipe, redirect, chạy nền. */
#include <cerrno>
#include <csignal>
#include <cstdio>
#include <fcntl.h>
#include <iostream>
#include <sys/wait.h>
#include <unistd.h>
#include "shell.hpp"

static bool apply_redirects(const Command &c)
{
    if (c.in) {
        int fd = open(c.in->c_str(), O_RDONLY);
        if (fd < 0) {
            std::perror(c.in->c_str());
            return false;
        }
        dup2(fd, 0);
        close(fd);
    }
    if (c.out) {
        int fd = open(c.out->c_str(), O_WRONLY | O_CREAT | (c.append ? O_APPEND : O_TRUNC), 0644);
        if (fd < 0) {
            std::perror(c.out->c_str());
            return false;
        }
        dup2(fd, 1);
        close(fd);
    }
    return true;
}

/* Built-in đơn lẻ chạy ngay trong shell (để cd/export có tác dụng); redirect tạm rồi khôi phục */
static int run_builtin_here(const Command &c, Builtin fn)
{
    int save_in = dup(0), save_out = dup(1), st = 1;
    if (apply_redirects(c)) st = fn(c.argv);
    std::cout.flush();
    dup2(save_in, 0);
    dup2(save_out, 1);
    close(save_in);
    close(save_out);
    return st;
}

/* Tiến trình con: nối stdin/stdout, redirect, rồi exec. Không bao giờ return. */
[[noreturn]] static void run_child(const Pipeline &pl, size_t i, int in_fd, int out_fd, int unused_fd, pid_t pgid)
{
    const Command &c = pl.cmds[i];
    if (pl.background) setpgid(0, pgid);  /* nhóm riêng: Ctrl+C không giết job nền */
    std::signal(SIGINT, SIG_DFL);
    std::signal(SIGQUIT, SIG_DFL);        /* shell bỏ qua Ctrl+\, lệnh con thì không */
    if (in_fd >= 0) {
        dup2(in_fd, 0);
        close(in_fd);
    } else if (pl.background) {
        int nul = open("/dev/null", O_RDONLY);  /* job nền không đọc bàn phím */
        dup2(nul, 0);
        close(nul);
    }
    if (out_fd >= 0) {
        dup2(out_fd, 1);
        close(out_fd);
        close(unused_fd);
    }
    if (!apply_redirects(c)) _exit(1);
    if (c.argv.empty()) _exit(0);

    if (Builtin fn = builtin_find(c.argv[0])) {
        int st = fn(c.argv);
        std::cout.flush();
        _exit(st);
    }
    std::vector<char *> args;  /* execvp cần mảng char* kết thúc bằng NULL */
    for (const std::string &a : c.argv) args.push_back(const_cast<char *>(a.c_str()));
    args.push_back(nullptr);
    execvp(args[0], args.data());
    if (errno == ENOENT) {
        std::cerr << "myshell: " << c.argv[0] << ": command not found\n";
        _exit(127);
    }
    std::perror(args[0]);
    _exit(126);
}

int execute_pipeline(Pipeline &pl)
{
    size_t n = pl.cmds.size();
    if (n == 1 && !pl.background) {
        if (pl.cmds[0].argv.empty()) return 0;
        if (Builtin fn = builtin_find(pl.cmds[0].argv[0])) return run_builtin_here(pl.cmds[0], fn);
    }

    std::vector<pid_t> pids;
    pid_t pgid = 0;
    int prev = -1;  /* đầu đọc của pipe phía trước */
    std::cout.flush();
    for (size_t i = 0; i < n; i++) {
        int fd[2] = {-1, -1};
        if (i < n - 1 && pipe(fd) < 0) {
            std::perror("pipe");
            break;
        }
        pid_t pid = fork();
        if (pid < 0) {
            std::perror("fork");
            if (fd[0] >= 0) {
                close(fd[0]);
                close(fd[1]);
            }
            break;
        }
        if (pid == 0) run_child(pl, i, prev, fd[1], fd[0], pgid);

        if (pl.background) {
            if (!pgid) pgid = pid;
            setpgid(pid, pgid);
        }
        pids.push_back(pid);
        if (prev >= 0) close(prev);
        if (fd[1] >= 0) close(fd[1]);
        prev = fd[0];
    }
    if (prev >= 0) close(prev);
    if (pids.empty()) return 1;

    if (pl.background) {
        int id = jobs_add(pgid, pl.line);
        std::cout << "[" << id << "] " << pgid << "\n";
        return 0;
    }

    int st = 0;
    for (size_t i = 0; i < pids.size(); i++) {
        int s = 0;
        while (waitpid(pids[i], &s, 0) < 0 && errno == EINTR) {}  /* Ctrl+C: con chết, shell chờ tiếp */
        if (i == pids.size() - 1) st = WIFEXITED(s) ? WEXITSTATUS(s) : 128 + WTERMSIG(s);
    }
    return st;
}
