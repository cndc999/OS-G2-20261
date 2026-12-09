/* main.cpp — vòng lặp REPL: in prompt -> đọc dòng -> parse -> expand -> execute.
 * ./myshell          : chế độ tương tác
 * ./myshell file.sh  : chạy từng dòng trong file */
#include <cerrno>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <unistd.h>
#include "shell.hpp"

int last_status = 0;

int run_line(const std::string &line)
{
    Pipeline pl;
    if (!parse_line(line, pl)) return last_status = 2;
    if (!pl.cmds.empty()) last_status = expand_pipeline(pl) ? execute_pipeline(pl) : 1;
    return last_status;
}

static void on_sigint(int)
{
    (void)!write(STDOUT_FILENO, "\n", 1);
}

int main(int argc, char **argv)
{
    FILE *in = stdin;
    if (argc > 1 && !(in = std::fopen(argv[1], "r"))) {
        std::perror(argv[1]);
        return 1;
    }
    bool interactive = in == stdin && isatty(STDIN_FILENO);

    /* Chỉ ở chế độ tương tác. Khi chạy script, Ctrl+C dừng cả script như bash. */
    if (interactive) {
        /* Ctrl+C không giết shell. Không dùng SA_RESTART để getline bị ngắt -> in lại prompt.
         * Handler tự reset về mặc định khi tiến trình con exec. */
        struct sigaction sa {};
        sa.sa_handler = on_sigint;
        sigaction(SIGINT, &sa, nullptr);
        std::signal(SIGQUIT, SIG_IGN);  /* Ctrl+\ không giết shell; run_child đặt lại mặc định */
        /* shortcut: chưa có job control nên Ctrl+Z bị bỏ qua, lệnh con cũng thừa hưởng;
         * muốn có Ctrl+Z/bg thì phải chờ bằng WUNTRACED và quản lý job bị dừng. */
        std::signal(SIGTSTP, SIG_IGN);
    }

    /* Dùng ::getline của POSIX thay vì std::getline: cần phân biệt Ctrl+C (EINTR) với EOF. */
    char *buf = nullptr;
    size_t cap = 0;
    for (;;) {
        jobs_reap();
        if (interactive) {
            std::error_code ec;
            auto cwd = std::filesystem::current_path(ec);
            std::cout << "myshell:" << (ec ? "?" : cwd.string()) << "$ " << std::flush;
        }
        errno = 0;
        if (getline(&buf, &cap, in) < 0) {
            if (errno == EINTR) {
                clearerr(in);
                continue;
            }
            break;  /* EOF (Ctrl+D) */
        }
        std::string line(buf);
        run_line(line.substr(0, line.find_first_of("\r\n")));
    }
    if (interactive) std::cout << "exit\n";
    std::free(buf);
    return last_status;
}
