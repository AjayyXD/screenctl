#define _GNU_SOURCE
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include "env.h"
#include "hypr.h"
#include "state.h"
#include "util.h"

void state_save(const State *s)
{
    mkdir(g_dir, 0700);
    int fd = open(g_state, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (fd < 0)
        return;
    char b[700];
    int n = snprintf(b, sizeof b, "pid=%d\nmode=%s\noutput=%s\ncreated=%s\nbind=%s\nport=%d\nsize=%s\npos=%s\nfps=%d\ncursor=%d\n",
                     (int)s->pid, s->mode, s->output, s->created, s->bind, s->port, s->size, s->pos, s->fps, s->cursor);
    ssize_t r = write(fd, b, (size_t)n);
    (void)r;
    close(fd);
}

int state_load(State *s)
{
    FILE *f = fopen(g_state, "r");
    if (!f)
        return 0;
    memset(s, 0, sizeof *s);
    char line[300];
    while (fgets(line, sizeof line, f))
    {
        line[strcspn(line, "\n")] = 0;
        char *eq = strchr(line, '=');
        if (!eq)
            continue;
        *eq = 0;
        const char *k = line, *v = eq + 1;
        if (!strcmp(k, "pid"))
            s->pid = atoi(v);
        else if (!strcmp(k, "mode"))
            snprintf(s->mode, sizeof s->mode, "%s", v);
        else if (!strcmp(k, "output"))
            snprintf(s->output, sizeof s->output, "%s", v);
        else if (!strcmp(k, "created"))
            snprintf(s->created, sizeof s->created, "%s", v);
        else if (!strcmp(k, "bind"))
            snprintf(s->bind, sizeof s->bind, "%s", v);
        else if (!strcmp(k, "port"))
            s->port = atoi(v);
        else if (!strcmp(k, "size"))
            snprintf(s->size, sizeof s->size, "%s", v);
        else if (!strcmp(k, "pos"))
            snprintf(s->pos, sizeof s->pos, "%s", v);
        else if (!strcmp(k, "fps"))
            s->fps = atoi(v);
        else if (!strcmp(k, "cursor"))
            s->cursor = atoi(v);
    }
    fclose(f);
    return s->pid > 1;
}

static int base_is_wayvnc(const char *path)
{
    const char *b = strrchr(path, '/');
    return !strcmp(b ? b + 1 : path, "wayvnc");
}

/* only ever signal a process that really is the wayvnc we started */
static int pid_is_wayvnc(pid_t p)
{
    char path[64], buf[512] = "";
    snprintf(path, sizeof path, "/proc/%d/comm", (int)p);
    FILE *f = fopen(path, "r");
    if (!f)
        return 0;
    if (!fgets(buf, sizeof buf, f))
        buf[0] = 0;
    fclose(f);
    buf[strcspn(buf, "\n")] = 0;
    if (!strcmp(buf, "wayvnc"))
        return 1;
    snprintf(path, sizeof path, "/proc/%d/cmdline", (int)p); /* argv[0], or argv[1] when run through an interpreter */
    f = fopen(path, "r");
    if (!f)
        return 0;
    size_t k = fread(buf, 1, sizeof buf - 2, f);
    fclose(f);
    buf[k] = buf[k + 1] = 0;
    const char *a0 = buf;
    const char *a1 = a0 + strlen(a0) + 1;
    return base_is_wayvnc(a0) || (*a1 && base_is_wayvnc(a1));
}

/* loads the state and checks that wayvnc is really still running; cleans up after a crash */
int state_live(State *s)
{
    if (!state_load(s))
        return 0;
    if (kill(s->pid, 0) == 0 && pid_is_wayvnc(s->pid))
        return 1;
    remove_headless(s->created);
    unlink(g_state);
    return 0;
}

void stop_wayvnc(pid_t pid)
{
    if (pid <= 1 || !pid_is_wayvnc(pid))
        return;
    kill(pid, SIGTERM);
    for (int i = 0; i < 30 && kill(pid, 0) == 0; i++)
        msleep(100);
    if (kill(pid, 0) == 0 && pid_is_wayvnc(pid))
    {
        kill(pid, SIGKILL);
        for (int i = 0; i < 10 && kill(pid, 0) == 0; i++)
            msleep(100);
    }
}

void do_stop(const State *s)
{
    stop_wayvnc(s->pid);
    remove_headless(s->created);
    unlink(g_state);
}
