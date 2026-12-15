#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "proc.h"
#include "util.h"

/* runs argv (no shell), captures stdout+stderr; returns exit code, -1 on timeout, -2 on local failure */
int run_capture(char *const argv[], char *out, size_t n, int timeout_ms)
{
    int pfd[2];
    out[0] = 0;
    if (pipe(pfd) < 0)
        return -2;
    pid_t pid = fork();
    if (pid < 0)
    {
        close(pfd[0]);
        close(pfd[1]);
        return -2;
    }
    if (pid == 0)
    {
        dup2(pfd[1], 1);
        dup2(pfd[1], 2);
        close(pfd[0]);
        close(pfd[1]);
        int dn = open("/dev/null", O_RDONLY);
        if (dn >= 0)
            dup2(dn, 0);
        execvp(argv[0], argv);
        _exit(127);
    }
    close(pfd[1]);
    size_t got = 0;
    long long end = now_ms() + timeout_ms;
    int timedout = 0;
    for (;;)
    {
        long long left = end - now_ms();
        if (left <= 0)
        {
            timedout = 1;
            break;
        }
        struct pollfd p = {pfd[0], POLLIN, 0};
        int r = poll(&p, 1, (int)left);
        if (r < 0 && errno == EINTR)
            continue;
        if (r == 0)
        {
            timedout = 1;
            break;
        }
        if (r < 0)
            break;
        char tmp[4096];
        ssize_t k = read(pfd[0], tmp, sizeof tmp);
        if (k <= 0)
            break;
        if (got + (size_t)k < n)
        {
            memcpy(out + got, tmp, (size_t)k);
            got += (size_t)k;
        }
    }
    out[got] = 0;
    close(pfd[0]);
    if (timedout)
    {
        kill(pid, SIGKILL);
        waitpid(pid, NULL, 0);
        return -1;
    }
    int st = 0;
    waitpid(pid, &st, 0);
    return WIFEXITED(st) ? WEXITSTATUS(st) : -2;
}
