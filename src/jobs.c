/* jobs.c — bảng job nền. Không dùng SIGCHLD handler (dễ tranh chấp với waitpid của
 * lệnh foreground); thay vào đó main gọi jobs_reap() trước mỗi prompt. */
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include "shell.h"

#define MAX_JOBS 64

typedef struct {
    int id;      /* 0 = ô trống */
    pid_t pgid;  /* mọi tiến trình của job chung 1 process group */
    char *cmd;
} Job;

static Job jobs[MAX_JOBS];

int jobs_add(pid_t pgid, const char *cmd)
{
    int id = 1;
    for (int i = 0; i < MAX_JOBS; i++)
        if (jobs[i].id >= id) id = jobs[i].id + 1;
    for (int i = 0; i < MAX_JOBS; i++)
        if (!jobs[i].id) {
            jobs[i] = (Job){id, pgid, strdup(cmd)};
            return id;
        }
    fprintf(stderr, "myshell: bảng job đầy\n");
    return 0;
}

/* Dọn mọi tiến trình đã xong trong nhóm; 1 nếu cả nhóm đã xong */
static int job_done(Job *j)
{
    pid_t r;
    while ((r = waitpid(-j->pgid, NULL, WNOHANG)) > 0) {}
    return r < 0 && errno == ECHILD;
}

static void job_remove(Job *j)
{
    free(j->cmd);
    j->id = 0;
}

void jobs_reap(void)
{
    for (int i = 0; i < MAX_JOBS; i++)
        if (jobs[i].id && job_done(&jobs[i])) {
            printf("[%d]+  Done\t\t%s\n", jobs[i].id, jobs[i].cmd);
            job_remove(&jobs[i]);
        }
    fflush(stdout);
}

void jobs_print(void)
{
    jobs_reap();
    for (int i = 0; i < MAX_JOBS; i++)
        if (jobs[i].id) printf("[%d]  Running\t\t%s\n", jobs[i].id, jobs[i].cmd);
}

int jobs_fg(int id)
{
    Job *j = NULL;
    for (int i = 0; i < MAX_JOBS; i++)
        if (jobs[i].id && (id ? jobs[i].id == id : (!j || jobs[i].id > j->id))) j = &jobs[i];
    if (!j) {
        fprintf(stderr, "fg: không có job này\n");
        return 1;
    }
    printf("%s\n", j->cmd);
    fflush(stdout);

    int st = 0, s;
    for (;;) {
        pid_t r = waitpid(-j->pgid, &s, 0);
        if (r > 0) {
            st = WIFEXITED(s) ? WEXITSTATUS(s) : 128 + WTERMSIG(s);
        } else if (errno == EINTR) {
            kill(-j->pgid, SIGINT);  /* job ở nhóm khác nên tự chuyển Ctrl+C cho nó */
        } else {
            break;
        }
    }
    job_remove(j);
    return st;
}
