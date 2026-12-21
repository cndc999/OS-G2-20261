/* jobs.cpp — bảng job nền. Không dùng SIGCHLD handler (dễ tranh chấp với waitpid của
 * lệnh foreground); thay vào đó main gọi jobs_reap() trước mỗi prompt. */
#include <algorithm>
#include <cerrno>
#include <csignal>
#include <iostream>
#include <sys/wait.h>
#include <unistd.h>
#include "shell.hpp"

namespace {
struct Job {
    int id;
    pid_t pgid;  
    std::string cmd;
};

std::vector<Job> jobs;

pid_t owner = 0;

bool job_done(const Job &j)
{
    pid_t r;
    while ((r = waitpid(-j.pgid, nullptr, WNOHANG)) > 0) {}
    return r < 0 && errno == ECHILD;
}
}  

int jobs_add(pid_t pgid, const std::string &cmd)
{
    int id = 1;
    for (const Job &j : jobs) id = std::max(id, j.id + 1);
    jobs.push_back({id, pgid, cmd});
    owner = getpid();
    return id;
}

void jobs_reap()
{
    std::cout.flush();
    if (getpid() != owner) return;
    for (auto it = jobs.begin(); it != jobs.end();) {
        if (job_done(*it)) {
            std::cout << "[" << it->id << "]+  Done\t\t" << it->cmd << "\n";
            it = jobs.erase(it);
        } else {
            ++it;
        }
    }
    std::cout.flush();
}

void jobs_print()
{
    jobs_reap();
    for (const Job &j : jobs) std::cout << "[" << j.id << "]  Running\t\t" << j.cmd << "\n";
}

int jobs_fg(int id)
{
    auto it = id ? std::find_if(jobs.begin(), jobs.end(), [id](const Job &j) { return j.id == id; })
                 : std::max_element(jobs.begin(), jobs.end(), [](const Job &a, const Job &b) { return a.id < b.id; });
    if (it == jobs.end()) {
        std::cerr << "fg: không có job này\n";
        return 1;
    }
    std::cout << it->cmd << std::endl;

    int st = 0, s;
    for (;;) {
        pid_t r = waitpid(-it->pgid, &s, 0);
        if (r > 0) {
            st = WIFEXITED(s) ? WEXITSTATUS(s) : 128 + WTERMSIG(s);
        } else if (errno == EINTR) {
            kill(-it->pgid, SIGINT);  
        } else {
            break;
        }
    }
    jobs.erase(it);
    return st;
}
