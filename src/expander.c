/* expander.c — biến từ thô thành argv: bỏ ngoặc, expand $VAR, `lệnh`, wildcard * ? [.
 *   '...'  : giữ nguyên tất cả
 *   "..."  : chỉ expand $VAR và `lệnh`
 *   không ngoặc : expand $VAR, `lệnh`, wildcard
 * Song song tạo 2 chuỗi: lit (giá trị thật) và pat (mẫu glob, ký tự trong ngoặc được escape). */
#include <ctype.h>
#include <errno.h>
#include <glob.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#include "shell.h"

typedef struct {
    FILE *lit, *pat;
    char *lbuf, *pbuf;
    size_t llen, plen;
    int wild;    /* có * ? [ không nằm trong ngoặc */
    int quoted;  /* có dấu ngoặc: từ rỗng vẫn giữ lại (vd "") */
} Word;

static void put(Word *w, char c, int quoted)
{
    fputc(c, w->lit);
    if (quoted && strchr("*?[\\", c)) fputc('\\', w->pat);
    fputc(c, w->pat);
}

static void put_str(Word *w, const char *s)
{
    while (*s) put(w, *s++, 1);
}

/* $NAME, ${NAME}, $? — p trỏ vào '$', trả về vị trí sau biến */
static const char *expand_var(Word *w, const char *p)
{
    p++;
    if (*p == '?') {
        char num[16];
        snprintf(num, sizeof num, "%d", last_status);
        put_str(w, num);
        return p + 1;
    }
    int brace = *p == '{';
    if (brace) p++;
    char name[256];
    size_t n = 0;
    while ((isalnum((unsigned char)*p) || *p == '_') && n < sizeof name - 1) name[n++] = *p++;
    name[n] = 0;
    if (brace && *p == '}') p++;
    if (n == 0 && !brace) {
        put(w, '$', 1);  /* '$' đứng một mình là ký tự thường */
        return p;
    }
    const char *v = getenv(name);
    if (v) put_str(w, v);
    return p;
}

/* `lệnh` — chạy lệnh bằng chính shell này trong tiến trình con, lấy stdout qua pipe */
static const char *expand_cmd(Word *w, const char *p, int quoted)
{
    /* tìm dấu đóng theo đúng quy tắc của read_word (bỏ qua \x), parser đã đảm bảo có */
    const char *end = p + 1;
    while (*end != '`') end += end[0] == '\\' && end[1] ? 2 : 1;
    char *inner = strndup(p + 1, end - p - 1);
    int fd[2];
    if (pipe(fd) < 0) {
        perror("pipe");
        free(inner);
        return end + 1;
    }
    fflush(stdout);
    pid_t pid = fork();
    if (pid == 0) {
        close(fd[0]);
        dup2(fd[1], 1);
        close(fd[1]);
        int st = run_line(inner);
        fflush(stdout);
        _exit(st);  /* không dùng exit(): nó kéo lùi vị trí đọc file script dùng chung với shell cha */
    }
    close(fd[1]);

    char *out = NULL, buf[4096];
    size_t len = 0;
    FILE *m = open_memstream(&out, &len);
    ssize_t r;
    while ((r = read(fd[0], buf, sizeof buf)) != 0) {
        if (r < 0) {
            if (errno == EINTR) continue;
            break;
        }
        fwrite(buf, 1, r, m);
    }
    fclose(m);
    close(fd[0]);
    if (pid > 0)
        while (waitpid(pid, NULL, 0) < 0 && errno == EINTR) {}
    else
        perror("fork");

    while (len && out[len - 1] == '\n') out[--len] = 0;  /* bỏ \n cuối như bash */
    /* shortcut: không tách từ theo kết quả, chỉ đổi \n thành dấu cách khi không có ngoặc */
    if (!quoted)
        for (char *s = out; *s; s++)
            if (*s == '\n') *s = ' ';
    put_str(w, out);
    free(out);
    free(inner);
    return end + 1;
}

static void add_arg(char ***argv, int *argc, char *s)
{
    *argv = realloc(*argv, (*argc + 2) * sizeof **argv);
    (*argv)[(*argc)++] = s;
    (*argv)[*argc] = NULL;
}

/* Expand 1 từ thô, thêm 0..n phần tử vào argv */
static void expand_word(const char *s, char ***argv, int *argc)
{
    Word w = {0};
    w.lit = open_memstream(&w.lbuf, &w.llen);
    w.pat = open_memstream(&w.pbuf, &w.plen);

    const char *home = getenv("HOME");
    if (s[0] == '~' && (s[1] == 0 || s[1] == '/') && home) {
        put_str(&w, home);  /* ~ và ~/... -> $HOME (không làm ~user) */
        s++;
    }
    for (const char *p = s; *p;) {
        if (*p == '\'') {
            w.quoted = 1;
            for (p++; *p != '\''; p++) put(&w, *p, 1);
            p++;
        } else if (*p == '"') {
            w.quoted = 1;
            for (p++; *p != '"';) {
                if (*p == '\\' && p[1] && strchr("\"\\$`", p[1])) {
                    put(&w, p[1], 1);
                    p += 2;
                } else if (*p == '$') {
                    p = expand_var(&w, p);
                } else if (*p == '`') {
                    p = expand_cmd(&w, p, 1);
                } else {
                    put(&w, *p++, 1);
                }
            }
            p++;
        } else if (*p == '\\') {
            w.quoted = 1;
            p++;
            if (*p) put(&w, *p++, 1);
        } else if (*p == '$') {
            p = expand_var(&w, p);
        } else if (*p == '`') {
            p = expand_cmd(&w, p, 0);
        } else {
            if (*p == '*' || *p == '?' || *p == '[') w.wild = 1;
            put(&w, *p++, 0);
        }
    }
    fclose(w.lit);
    fclose(w.pat);

    int matched = 0;
    if (w.wild) {
        glob_t g;
        if (glob(w.pbuf, 0, NULL, &g) == 0) {
            for (size_t i = 0; i < g.gl_pathc; i++) add_arg(argv, argc, strdup(g.gl_pathv[i]));
            matched = 1;
        }
        globfree(&g);
    }
    /* không khớp file nào -> giữ nguyên chữ (như bash); từ rỗng không ngoặc ($KHONG_CO) -> bỏ */
    if (!matched && (w.llen || w.quoted)) add_arg(argv, argc, strdup(w.lbuf));
    free(w.lbuf);
    free(w.pbuf);
}

static int expand_redirect(char **target)
{
    if (!*target) return 0;
    char **v = NULL;
    int n = 0;
    expand_word(*target, &v, &n);
    if (n != 1) {
        fprintf(stderr, "myshell: %s: ambiguous redirect\n", *target);
        for (int i = 0; i < n; i++) free(v[i]);
        free(v);
        return -1;
    }
    free(*target);
    *target = v[0];
    free(v);
    return 0;
}

int expand_pipeline(Pipeline *pl)
{
    for (int i = 0; i < pl->ncmds; i++) {
        Command *c = &pl->cmds[i];
        int argc = 0;
        c->argv = calloc(1, sizeof *c->argv);
        for (int j = 0; j < c->nwords; j++) expand_word(c->words[j], &c->argv, &argc);
        if (expand_redirect(&c->in) < 0 || expand_redirect(&c->out) < 0) return -1;
    }
    return 0;
}
