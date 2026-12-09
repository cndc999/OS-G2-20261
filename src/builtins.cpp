/* builtins.cpp — lệnh nội trú. Thêm lệnh mới = viết hàm + thêm 1 dòng vào bảng `table`. */
#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <unistd.h>
#include "shell.hpp"

extern char **environ;

static int bi_cd(const Args &argv)
{
    const char *dir;
    bool print = false;
    if (argv.size() < 2) {
        dir = std::getenv("HOME");
    } else if (argv[1] == "-") {
        dir = std::getenv("OLDPWD");
        print = true;
    } else {
        dir = argv[1].c_str();
    }
    if (!dir) {
        std::cerr << "cd: HOME/OLDPWD chưa được đặt\n";
        return 1;
    }
    std::error_code ec;
    std::string old = std::filesystem::current_path(ec).string();  /* lỗi -> chuỗi rỗng */
    if (chdir(dir) < 0) {
        std::cerr << "cd: " << dir << ": " << std::strerror(errno) << "\n";
        return 1;
    }
    setenv("OLDPWD", old.c_str(), 1);
    auto cwd = std::filesystem::current_path(ec);
    if (!ec) {
        setenv("PWD", cwd.c_str(), 1);
        if (print) std::cout << cwd.string() << "\n";
    }
    return 0;
}

static int bi_pwd(const Args &)
{
    std::error_code ec;
    auto cwd = std::filesystem::current_path(ec);
    if (ec) {
        std::cerr << "pwd: " << ec.message() << "\n";
        return 1;
    }
    std::cout << cwd.string() << "\n";
    return 0;
}

static int bi_echo(const Args &argv)
{
    size_t i = 1;
    bool newline = true;
    if (argv.size() > 1 && argv[1] == "-n") {
        newline = false;
        i++;
    }
    for (; i < argv.size(); i++) std::cout << argv[i] << (i + 1 < argv.size() ? " " : "");
    if (newline) std::cout << "\n";
    return 0;
}

static int bi_exit(const Args &argv)
{
    int st = last_status;
    if (argv.size() > 1) {
        char *end;
        st = static_cast<int>(std::strtol(argv[1].c_str(), &end, 10));
        if (argv[1].empty() || *end) {
            std::cerr << "exit: " << argv[1] << ": cần một số\n";
            st = 2;  /* như bash */
        }
    }
    std::cout.flush();
    /* _exit thay vì exit(): exit có thể chạy trong tiến trình con (exit | cat) và kéo lùi
     * vị trí đọc file script dùng chung với shell cha */
    _exit(st & 0xff);
}

/* tên hợp lệ: chữ cái hoặc _ đứng đầu, sau đó chữ, số, _ (setenv không tự kiểm tra) */
static bool valid_name(const std::string &n)
{
    auto word_char = [](unsigned char c) { return std::isalnum(c) || c == '_'; };
    return !n.empty() && !std::isdigit(static_cast<unsigned char>(n[0])) &&
           std::all_of(n.begin(), n.end(), word_char);
}

static int bi_export(const Args &argv)
{
    if (argv.size() < 2) {
        for (char **e = environ; *e; e++) std::cout << "export " << *e << "\n";
        return 0;
    }
    int st = 0;
    for (size_t i = 1; i < argv.size(); i++) {
        size_t eq = argv[i].find('=');
        if (eq == std::string::npos) continue;  /* `export NAME` không có giá trị: bỏ qua */
        std::string name = argv[i].substr(0, eq);
        if (!valid_name(name) || setenv(name.c_str(), argv[i].c_str() + eq + 1, 1) < 0) {
            std::cerr << "export: '" << name << "': tên không hợp lệ\n";
            st = 1;
        }
    }
    return st;
}

static int bi_unset(const Args &argv)
{
    for (size_t i = 1; i < argv.size(); i++) unsetenv(argv[i].c_str());
    return 0;
}

static int bi_jobs(const Args &)
{
    jobs_print();
    return 0;
}

static int bi_fg(const Args &argv)
{
    int id = argv.size() > 1 ? std::atoi(argv[1].c_str() + (argv[1][0] == '%')) : 0;
    return jobs_fg(id);
}

static int bi_help(const Args &);

static const struct {
    const char *name;
    Builtin fn;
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

static int bi_help(const Args &)
{
    std::cout << "Lệnh nội trú của myshell:\n";
    for (const auto &b : table) std::cout << "  " << b.usage << "\n";
    return 0;
}

Builtin builtin_find(const std::string &name)
{
    for (const auto &b : table)
        if (name == b.name) return b.fn;
    return nullptr;
}
