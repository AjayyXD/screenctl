#define _GNU_SOURCE
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

#include "env.h"
#include "util.h"

char g_runtime[160], g_dir[200], g_state[240], g_log[240];

void setup_env(void)
{
    const char *x = getenv("XDG_RUNTIME_DIR");
    if (x && *x)
        snprintf(g_runtime, sizeof g_runtime, "%s", x);
    else
        snprintf(g_runtime, sizeof g_runtime, "/run/user/%u", (unsigned)getuid());
    setenv("XDG_RUNTIME_DIR", g_runtime, 1);

    const char *p = getenv("PATH");
    char np[1024];
    snprintf(np, sizeof np, "%s%s/usr/local/bin:/usr/bin:/bin", p ? p : "", p && *p ? ":" : "");
    setenv("PATH", np, 1);

    const char *w = getenv("WAYLAND_DISPLAY");
    if (!w || !*w)
    {
        DIR *d = opendir(g_runtime);
        if (d)
        {
            char best[64] = "";
            struct dirent *e;
            while ((e = readdir(d)))
            {
                if (strncmp(e->d_name, "wayland-", 8) || strchr(e->d_name + 8, '.'))
                    continue;
                char path[440];
                struct stat st;
                snprintf(path, sizeof path, "%s/%s", g_runtime, e->d_name);
                if (strlen(e->d_name) < sizeof best && stat(path, &st) == 0 && S_ISSOCK(st.st_mode) && (!best[0] || strcmp(e->d_name, best) < 0))
                    snprintf(best, sizeof best, "%s", e->d_name);
            }
            closedir(d);
            if (best[0])
                setenv("WAYLAND_DISPLAY", best, 1);
        }
    }

    const char *h = getenv("HYPRLAND_INSTANCE_SIGNATURE");
    if (!h || !*h)
    {
        char hd[260];
        snprintf(hd, sizeof hd, "%s/hypr", g_runtime);
        DIR *d = opendir(hd);
        if (d)
        {
            char best[128] = "";
            time_t best_t = 0;
            struct dirent *e;
            while ((e = readdir(d)))
            {
                if (e->d_name[0] == '.' || !valid_name(e->d_name) || strlen(e->d_name) >= sizeof best)
                    continue;
                char sock[640];
                struct stat st;
                snprintf(sock, sizeof sock, "%s/%s/.socket.sock", hd, e->d_name);
                if (stat(sock, &st) == 0 && (!best[0] || st.st_mtime > best_t))
                {
                    snprintf(best, sizeof best, "%s", e->d_name);
                    best_t = st.st_mtime;
                }
            }
            closedir(d);
            if (best[0])
                setenv("HYPRLAND_INSTANCE_SIGNATURE", best, 1);
        }
    }

    snprintf(g_dir, sizeof g_dir, "%s/screenctl", g_runtime);
    snprintf(g_state, sizeof g_state, "%s/state", g_dir);
    snprintf(g_log, sizeof g_log, "%s/wayvnc.log", g_dir);
}
