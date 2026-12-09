/* parser.c — tách dòng lệnh thành Pipeline: từ, |, <, >, >>, &.
 * Không expand gì cả; chỉ cần nhận biết ngoặc để không tách nhầm "hello world". */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "shell.h"

static int is_op(char c) { return c == '|' || c == '<' || c == '>' || c == '&'; }

/* Đọc 1 từ thô tại *pp, giữ nguyên dấu ngoặc/backslash. NULL nếu thiếu ngoặc đóng. */
static char *read_word(const char **pp)
{
    const char *p = *pp, *start = p;
    while (*p && !isspace((unsigned char)*p) && !is_op(*p)) {
        if (*p == '\\') {
            p++;
            if (*p) p++;
        } else if (*p == '\'' || *p == '"' || *p == '`') {
            char q = *p++;
            while (*p && *p != q) {
                if (q != '\'' && *p == '\\' && p[1]) {
                    p++;  /* trong ".." và `..` cho phép \" \` */
                } else if (q == '"' && *p == '`') {
                    /* `..` nằm trong ".." cũng phải có dấu đóng */
                    for (p++; *p && *p != '`'; p++)
                        if (*p == '\\' && p[1]) p++;
                    if (!*p) {
                        q = '`';
                        break;
                    }
                }
                p++;
            }
            if (!*p) {
                fprintf(stderr, "myshell: thiếu dấu đóng %c\n", q);
                return NULL;
            }
            p++;
        } else {
            p++;
        }
    }
    *pp = p;
    return strndup(start, p - start);
}

int parse_line(const char *line, Pipeline *pl)
{
    memset(pl, 0, sizeof *pl);
    pl->line = strdup(line);
    pl->ncmds = 1;
    Command *c = &pl->cmds[0];
    const char *p = line;

    for (;;) {
        while (isspace((unsigned char)*p)) p++;
        if (!*p || *p == '#') break;            /* hết dòng hoặc comment */
        if (pl->background) goto syntax;        /* & chỉ được đứng cuối dòng */

        if (*p == '|') {
            if (c->nwords == 0 || pl->ncmds == MAX_CMDS) goto syntax;
            c = &pl->cmds[pl->ncmds++];
            p++;
        } else if (*p == '&') {
            pl->background = 1;
            p++;
        } else if (*p == '<' || *p == '>') {
            int in = *p == '<', app = p[0] == '>' && p[1] == '>';
            p += app ? 2 : 1;
            while (isspace((unsigned char)*p)) p++;
            if (!*p || is_op(*p)) goto syntax;
            char *w = read_word(&p);
            if (!w) goto fail;
            char **dst = in ? &c->in : &c->out;
            free(*dst);                         /* redirect sau ghi đè redirect trước */
            *dst = w;
            if (!in) c->append = app;
        } else {
            if (c->nwords == MAX_WORDS - 1) goto syntax;
            char *w = read_word(&p);
            if (!w) goto fail;
            c->words[c->nwords++] = w;
            if ((*p == '<' || *p == '>') && w[strspn(w, "0123456789")] == 0) {
                /* 2> , 1>> ...: không lặng lẽ chạy `ls 2` như một đối số */
                fprintf(stderr, "myshell: chưa hỗ trợ redirect theo số fd (%s%c)\n", w, *p);
                goto fail;
            }
        }
    }

    if (c->nwords == 0) {
        if (pl->ncmds > 1 || pl->background || c->in || c->out) goto syntax;
        pl->ncmds = 0;                          /* dòng trống */
    }
    return 0;

syntax:
    fprintf(stderr, "myshell: lỗi cú pháp\n");
fail:
    pipeline_free(pl);
    return -1;
}

void pipeline_free(Pipeline *pl)
{
    for (int i = 0; i < MAX_CMDS; i++) {
        Command *c = &pl->cmds[i];
        for (int j = 0; j < c->nwords; j++) free(c->words[j]);
        if (c->argv)
            for (char **a = c->argv; *a; a++) free(*a);
        free(c->argv);
        free(c->in);
        free(c->out);
    }
    free(pl->line);
    memset(pl, 0, sizeof *pl);
}
