/* expander.cpp — biến từ thô thành argv: bỏ ngoặc, expand $VAR, `lệnh`, ~, wildcard * ? [.
 *   '...'  : giữ nguyên tất cả
 *   "..."  : chỉ expand $VAR và `lệnh`
 *   không ngoặc : expand $VAR, `lệnh`, ~, wildcard
 * Song song tạo 2 chuỗi: lit (giá trị thật) và pat (mẫu glob, ký tự trong ngoặc được escape). */
#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <glob.h>
#include <iostream>
#include <sys/wait.h>
#include <unistd.h>
#include "shell.hpp"

/* ký tự thứ k, hoặc '\0' nếu đã hết chuỗi */
static char at(const std::string &s, size_t k) { return k < s.size() ? s[k] : '\0'; }

namespace {
struct Word {
    std::string lit, pat;
    bool wild = false;    /* có * ? [ không nằm trong ngoặc */
    bool quoted = false;  /* có dấu ngoặc: từ rỗng vẫn giữ lại (vd "") */

    void put(char c, bool in_quote)
    {
        lit += c;
        if (in_quote && std::strchr("*?[\\", c)) pat += '\\';
        pat += c;
    }
    void put_str(const std::string &s)
    {
        for (char c : s) put(c, true);
    }
};
}  // namespace

/* $NAME, ${NAME}, $? — i trỏ vào '$', trả về vị trí sau biến */
static size_t expand_var(Word &w, const std::string &s, size_t i)
{
    i++;
    if (at(s, i) == '?') {
        w.put_str(std::to_string(last_status));
        return i + 1;
    }
    bool brace = at(s, i) == '{';
    if (brace) i++;
    std::string name;
    while (std::isalnum(static_cast<unsigned char>(at(s, i))) || at(s, i) == '_') name += s[i++];
    if (brace && at(s, i) == '}') i++;
    if (name.empty() && !brace) {
        w.put('$', true);  /* '$' đứng một mình là ký tự thường */
        return i;
    }
    if (const char *v = std::getenv(name.c_str())) w.put_str(v);
    return i;
}

/* `lệnh` — chạy lệnh bằng chính shell này trong tiến trình con, lấy stdout qua pipe */
static size_t expand_cmd(Word &w, const std::string &s, size_t i, bool quoted)
{
    /* tìm dấu đóng theo đúng quy tắc của read_word (bỏ qua \x), parser đã đảm bảo có */
    size_t end = i + 1;
    while (end < s.size() && s[end] != '`') end += s[end] == '\\' && at(s, end + 1) ? 2 : 1;
    std::string inner = s.substr(i + 1, end - i - 1);

    int fd[2];
    if (pipe(fd) < 0) {
        std::perror("pipe");
        return end + 1;
    }
    std::cout.flush();
    pid_t pid = fork();
    if (pid == 0) {
        close(fd[0]);
        dup2(fd[1], 1);
        close(fd[1]);
        int st = run_line(inner);
        std::cout.flush();
        _exit(st);  /* không dùng exit(): nó kéo lùi vị trí đọc file script dùng chung với shell cha */
    }
    close(fd[1]);

    std::string out;
    char buf[4096];
    ssize_t r;
    while ((r = read(fd[0], buf, sizeof buf)) != 0) {
        if (r < 0) {
            if (errno == EINTR) continue;
            break;
        }
        out.append(buf, r);
    }
    close(fd[0]);
    if (pid > 0)
        while (waitpid(pid, nullptr, 0) < 0 && errno == EINTR) {}
    else
        std::perror("fork");

    out.erase(std::remove(out.begin(), out.end(), '\0'), out.end());  /* bash cũng bỏ byte NUL */
    while (!out.empty() && out.back() == '\n') out.pop_back();       /* bỏ \n cuối như bash */
    /* shortcut: không tách từ theo kết quả, chỉ đổi \n thành dấu cách khi không có ngoặc */
    if (!quoted) std::replace(out.begin(), out.end(), '\n', ' ');
    w.put_str(out);
    return end + 1;
}

/* Expand 1 từ thô, thêm 0..n phần tử vào argv */
static void expand_word(const std::string &s, Args &argv)
{
    Word w;
    size_t i = 0;
    const char *home = std::getenv("HOME");
    if (at(s, 0) == '~' && (at(s, 1) == '\0' || at(s, 1) == '/') && home) {
        w.put_str(home);  /* ~ và ~/... -> $HOME (không làm ~user) */
        i = 1;
    }
    while (i < s.size()) {
        char c = s[i];
        if (c == '\'') {
            w.quoted = true;
            for (i++; i < s.size() && s[i] != '\''; i++) w.put(s[i], true);
            i++;
        } else if (c == '"') {
            w.quoted = true;
            for (i++; i < s.size() && s[i] != '"';) {
                if (s[i] == '\\' && at(s, i + 1) && std::strchr("\"\\$`", s[i + 1])) {
                    w.put(s[i + 1], true);
                    i += 2;
                } else if (s[i] == '$') {
                    i = expand_var(w, s, i);
                } else if (s[i] == '`') {
                    i = expand_cmd(w, s, i, true);
                } else {
                    w.put(s[i++], true);
                }
            }
            i++;
        } else if (c == '\\') {
            w.quoted = true;
            i++;
            if (i < s.size()) w.put(s[i++], true);
        } else if (c == '$') {
            i = expand_var(w, s, i);
        } else if (c == '`') {
            i = expand_cmd(w, s, i, false);
        } else {
            if (c == '*' || c == '?' || c == '[') w.wild = true;
            w.put(s[i++], false);
        }
    }

    if (w.wild) {
        glob_t g;
        int r = glob(w.pat.c_str(), 0, nullptr, &g);
        if (r == 0)
            for (size_t k = 0; k < g.gl_pathc; k++) argv.emplace_back(g.gl_pathv[k]);
        globfree(&g);
        if (r == 0) return;
    }
    /* không khớp file nào -> giữ nguyên chữ (như bash); từ rỗng không ngoặc ($KHONG_CO) -> bỏ */
    if (!w.lit.empty() || w.quoted) argv.push_back(w.lit);
}

static bool expand_redirect(std::optional<std::string> &target)
{
    if (!target) return true;
    Args v;
    expand_word(*target, v);
    if (v.size() != 1) {
        std::cerr << "myshell: " << *target << ": ambiguous redirect\n";
        return false;
    }
    target = v[0];
    return true;
}

bool expand_pipeline(Pipeline &pl)
{
    for (Command &c : pl.cmds) {
        c.argv.clear();
        for (const std::string &word : c.words) expand_word(word, c.argv);
        if (!expand_redirect(c.in) || !expand_redirect(c.out)) return false;
    }
    return true;
}
