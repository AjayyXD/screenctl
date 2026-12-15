#define _GNU_SOURCE
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "commands.h"
#include "env.h"
#include "hypr.h"
#include "json.h"
#include "net.h"
#include "state.h"
#include "status.h"
#include "util.h"

#define DEF_PORT 5900
#define DEF_FPS 30
#define DEF_SIZE "1920x1080"

static int parse_size(const char *s, int *w, int *h)
{
    char *e;
    long a = strtol(s, &e, 10);
    if (e == s || (*e != 'x' && *e != 'X'))
        return 0;
    const char *t = e + 1;
    long b = strtol(t, &e, 10);
    if (e == t || *e)
        return 0;
    if (a < 320 || a > 7680 || b < 200 || b > 4320)
        return 0;
    *w = (int)a;
    *h = (int)b;
    return 1;
}

static void log_tail(char *out, size_t n)
{
    out[0] = 0;
    FILE *f = fopen(g_log, "r");
    if (!f)
        return;
    char buf[400];
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, sz > (long)sizeof buf - 1 ? sz - ((long)sizeof buf - 1) : 0, SEEK_SET);
    size_t k = fread(buf, 1, sizeof buf - 1, f);
    fclose(f);
    buf[k] = 0;
    for (size_t i = 0; i < k; i++)
        if (buf[i] == '\n' || buf[i] == '\r')
            buf[i] = ' ';
    snprintf(out, n, "%s", buf);
}

static pid_t spawn_wayvnc(const char *out, int fps, int cursor, const char *bind_ip, int port)
{
    char fps_s[16], port_s[16];
    snprintf(fps_s, sizeof fps_s, "%d", fps);
    snprintf(port_s, sizeof port_s, "%d", port);
    char *argv[12];
    int n = 0;
    argv[n++] = "wayvnc";
    argv[n++] = "-o";
    argv[n++] = (char *)out;
    argv[n++] = "-f";
    argv[n++] = fps_s;
    if (cursor)
        argv[n++] = "-r";
    argv[n++] = (char *)bind_ip;
    argv[n++] = port_s;
    argv[n] = NULL;
    mkdir(g_dir, 0700);
    pid_t pid = fork();
    if (pid < 0)
        return -1;
    if (pid == 0)
    {
        setsid(); /* survive the end of the ssh session */
        signal(SIGHUP, SIG_IGN);
        int lg = open(g_log, O_WRONLY | O_CREAT | O_TRUNC, 0600);
        int dn = open("/dev/null", O_RDONLY);
        if (dn >= 0)
            dup2(dn, 0);
        if (lg >= 0)
        {
            dup2(lg, 1);
            dup2(lg, 2);
        }
        execvp(argv[0], argv);
        _exit(127);
    }
    return pid;
}

int cmd_start(int argc, char **argv)
{
    const char *C = "start";
    if (argc < 1 || (strcmp(argv[0], "mirror") && strcmp(argv[0], "extend")))
        return USAGE(C, "usage: screenctl start mirror|extend [options]");
    int extend = !strcmp(argv[0], "extend");
    const char *want_out = "", *size_s = DEF_SIZE, *pos_s = "right", *bind_arg = "";
    int fps = DEF_FPS, cursor = 1, port = DEF_PORT, port_given = 0;
    for (int i = 1; i < argc; i++)
    {
        const char *a = argv[i];
        const char *v = i + 1 < argc ? argv[i + 1] : NULL;
        if (!strcmp(a, "--cursor"))
            cursor = 1;
        else if (!strcmp(a, "--no-cursor"))
            cursor = 0;
        else if (!v)
            return USAGE(C, "option %s needs a value", a);
        else if (!strcmp(a, "--output"))
        {
            want_out = v;
            i++;
        }
        else if (!strcmp(a, "--size"))
        {
            size_s = v;
            i++;
        }
        else if (!strcmp(a, "--pos"))
        {
            pos_s = v;
            i++;
        }
        else if (!strcmp(a, "--bind"))
        {
            bind_arg = v;
            i++;
        }
        else if (!strcmp(a, "--fps"))
        {
            fps = atoi(v);
            i++;
        }
        else if (!strcmp(a, "--port"))
        {
            port = atoi(v);
            port_given = 1;
            i++;
        }
        else
            return USAGE(C, "unknown option %s", a);
    }
    int W = 0, H = 0;
    if (want_out[0] && !valid_name(want_out))
        return USAGE(C, "bad output name");
    if (extend && !parse_size(size_s, &W, &H))
        return USAGE(C, "bad --size (use WxH, e.g. 1920x1080)");
    if (strcmp(pos_s, "right") && strcmp(pos_s, "left") && strcmp(pos_s, "above") && strcmp(pos_s, "below"))
        return USAGE(C, "--pos must be right, left, above or below");
    if (fps < 1 || fps > 120)
        return USAGE(C, "--fps must be 1-120");
    if (port < 1024 || port > 65535)
        return USAGE(C, "--port must be 1024-65535");
    if (bind_arg[0] && !valid_ipv4(bind_arg))
        return USAGE(C, "--bind must be an IPv4 address");

    char bin[300];
    if (!find_bin("wayvnc", bin, sizeof bin))
        return FAIL(C, "NO_WAYVNC", "wayvnc is not installed on the laptop (sudo pacman -S wayvnc)");
    if (!find_bin("hyprctl", bin, sizeof bin))
        return FAIL(C, "NO_HYPRCTL", "hyprctl not found - is Hyprland installed?");

    char bind_ip[48];
    if (bind_arg[0])
        snprintf(bind_ip, sizeof bind_ip, "%s", bind_arg);
    else if (!tailnet_ip(bind_ip, sizeof bind_ip))
        return FAIL(C, "NO_TAILNET", "no tailnet address - is tailscale up on the laptop? (or pass --bind IP)");

    Mon mons[16];
    int nm = get_monitors(mons, 16);
    if (nm < 0)
        return FAIL(C, "NO_HYPRLAND", "can't talk to Hyprland - is it running (logged in on the laptop)?");
    if (nm == 0)
        return FAIL(C, "NO_OUTPUT", "Hyprland reports no outputs");

    /* work out what we will share, and whether this is already what is being shared */
    char share[64] = "", size_now[24] = "";
    if (!extend)
    {
        int pick = -1;
        for (int i = 0; i < nm; i++)
        {
            if (want_out[0] ? !strcmp(mons[i].name, want_out) : (mons[i].focused && !mons[i].headless))
            {
                pick = i;
                break;
            }
        }
        if (pick < 0 && !want_out[0])
            for (int i = 0; i < nm; i++)
                if (!mons[i].headless)
                {
                    pick = i;
                    break;
                }
        if (pick < 0)
            return FAIL(C, "NO_OUTPUT", want_out[0] ? "output %s does not exist" : "no output to share", want_out);
        snprintf(share, sizeof share, "%s", mons[pick].name);
        snprintf(size_now, sizeof size_now, "%dx%d", mons[pick].w, mons[pick].h);
    }

    State cur;
    if (state_live(&cur))
    {
        int same = !strcmp(cur.mode, argv[0]) && cur.fps == fps && cur.cursor == cursor && !strcmp(cur.bind, bind_ip) &&
                   (extend ? (!strcmp(cur.size, size_s) && !strcmp(cur.pos, pos_s)) : !strcmp(cur.output, share));
        if (same)
        {
            print_status(C, &cur);
            return 0;
        }
        do_stop(&cur);
        nm = get_monitors(mons, 16); /* the virtual output (if any) is gone now */
        if (nm <= 0)
            return FAIL(C, "NO_HYPRLAND", "can't talk to Hyprland any more");
    }

    State st;
    memset(&st, 0, sizeof st);
    snprintf(st.mode, sizeof st.mode, "%s", argv[0]);
    snprintf(st.bind, sizeof st.bind, "%s", bind_ip);
    snprintf(st.pos, sizeof st.pos, "%s", extend ? pos_s : "");
    st.fps = fps;
    st.cursor = cursor;

    /* extend: create a headless output and place it */
    if (extend)
    {
        Mon before[16];
        int nb = get_monitors(before, 16);
        char *mk[] = {"hyprctl", "output", "create", "headless", NULL};
        if (!hypr_ok(mk))
            return FAIL(C, "CREATE_FAILED", "could not create a virtual output (hyprctl output create headless failed)");
        char made[64] = "";
        for (int tries = 0; tries < 20 && !made[0]; tries++)
        {
            Mon after[16];
            int na = get_monitors(after, 16);
            for (int i = 0; i < na && !made[0]; i++)
            {
                int known = 0;
                for (int j = 0; j < nb; j++)
                    if (!strcmp(before[j].name, after[i].name))
                        known = 1;
                if (!known && after[i].headless)
                    snprintf(made, sizeof made, "%s", after[i].name);
            }
            if (!made[0])
                msleep(100);
        }
        if (!made[0])
            return FAIL(C, "CREATE_FAILED", "the virtual output did not appear");
        snprintf(st.created, sizeof st.created, "%s", made);

        int maxr = 0, maxb = 0;
        for (int i = 0; i < nb; i++)
        {
            double sc = before[i].scale > 0 ? before[i].scale : 1.0;
            int lw = (int)(before[i].w / sc + 0.5), lh = (int)(before[i].h / sc + 0.5);
            if (before[i].x + lw > maxr)
                maxr = before[i].x + lw;
            if (before[i].y + lh > maxb)
                maxb = before[i].y + lh;
        }
        int px = 0, py = 0;
        if (!strcmp(pos_s, "right"))
        {
            px = maxr;
            py = 0;
        }
        else if (!strcmp(pos_s, "left"))
        {
            px = -W;
            py = 0;
        }
        else if (!strcmp(pos_s, "above"))
        {
            px = 0;
            py = -H;
        }
        else
        {
            px = 0;
            py = maxb;
        }
        char spec[160];
        snprintf(spec, sizeof spec, "%s,%dx%d@%d,%dx%d,1", made, W, H, fps < 30 ? 30 : fps, px, py);
        char *kw[] = {"hyprctl", "keyword", "monitor", spec, NULL};
        if (!hypr_ok(kw))
        {
            remove_headless(made);
            return FAIL(C, "CONFIG_FAILED", "hyprctl rejected the virtual output settings (%s)", spec);
        }
        for (int tries = 0; tries < 15; tries++)
        { /* wait until Hyprland really applied the size */
            Mon now[16];
            int nn = get_monitors(now, 16), applied = 0;
            for (int i = 0; i < nn; i++)
                if (!strcmp(now[i].name, made) && now[i].w == W && now[i].h == H)
                    applied = 1;
            if (applied)
                break;
            msleep(100);
        }
        snprintf(share, sizeof share, "%s", made);
        snprintf(size_now, sizeof size_now, "%dx%d", W, H);
    }
    snprintf(st.output, sizeof st.output, "%s", share);
    snprintf(st.size, sizeof st.size, "%s", size_now);

    /* pick a free port, start wayvnc, wait until it listens */
    int tries_p = port_given ? 1 : 10;
    int chosen = -1;
    for (int i = 0; i < tries_p; i++)
        if (port_free(bind_ip, port + i))
        {
            chosen = port + i;
            break;
        }
    if (chosen < 0)
    {
        remove_headless(st.created);
        return FAIL(C, "PORT_BUSY", port_given ? "port %d is already in use" : "no free port in %d-%d", port, port + 9);
    }
    st.port = chosen;
    st.pid = spawn_wayvnc(share, fps, cursor, bind_ip, chosen);
    if (st.pid < 0)
    {
        remove_headless(st.created);
        return FAIL(C, "SYSTEM", "fork failed");
    }
    int ready = 0, died = 0;
    for (int i = 0; i < 50 && !ready && !died; i++)
    {
        int wst;
        if (waitpid(st.pid, &wst, WNOHANG) == st.pid)
        {
            died = 1;
            break;
        }
        if (tcp_listening(bind_ip, chosen))
            ready = 1;
        else
            msleep(100);
    }
    if (!ready)
    {
        char tail[420];
        log_tail(tail, sizeof tail);
        if (!died)
            stop_wayvnc(st.pid);
        remove_headless(st.created);
        return FAIL(C, "WAYVNC_FAILED", "wayvnc did not start%s%s", tail[0] ? ": " : "", tail);
    }
    state_save(&st);
    print_status(C, &st);
    return 0;
}
