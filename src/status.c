#define _GNU_SOURCE
#include <stdio.h>
#include <string.h>

#include "hypr.h"
#include "json.h"
#include "net.h"
#include "status.h"
#include "util.h"

void print_outputs_json(void)
{
    Mon m[16];
    int n = get_monitors(m, 16);
    printf("\"outputs\":[");
    for (int i = 0; i < (n > 0 ? n : 0); i++)
    {
        printf("%s{\"name\":", i ? "," : "");
        js(m[i].name);
        printf(",\"width\":%d,\"height\":%d,\"focused\":%s,\"headless\":%s}", m[i].w, m[i].h,
               m[i].focused ? "true" : "false", m[i].headless ? "true" : "false");
    }
    printf("]");
}

void print_status(const char *cmd, const State *st)
{
    char tip[48] = "", problem[220] = "", bin[300];
    int have_tip = tailnet_ip(tip, sizeof tip);
    if (!st)
    {
        Mon probe[2];
        if (!find_bin("wayvnc", bin, sizeof bin))
            snprintf(problem, sizeof problem, "wayvnc is not installed on the laptop (sudo pacman -S wayvnc)");
        else if (!find_bin("hyprctl", bin, sizeof bin))
            snprintf(problem, sizeof problem, "hyprctl not found - is Hyprland installed?");
        else if (get_monitors(probe, 2) < 0)
            snprintf(problem, sizeof problem, "can't talk to Hyprland - is it running (logged in on the laptop)?");
        else if (!have_tip)
            snprintf(problem, sizeof problem, "no tailnet address - is tailscale up on the laptop?");
    }
    printf("{\"ok\":true,\"cmd\":");
    js(cmd);
    printf(",\"running\":%s", st ? "true" : "false");
    printf(",\"mode\":");
    js(st ? st->mode : "");
    printf(",\"output\":");
    js(st ? st->output : "");
    printf(",\"size\":");
    js(st ? st->size : "");
    printf(",\"pos\":");
    js(st ? st->pos : "");
    printf(",\"fps\":%d,\"cursor\":%s", st ? st->fps : 0, st && st->cursor ? "true" : "false");
    printf(",\"bind\":");
    js(st ? st->bind : "");
    printf(",\"port\":%d", st ? st->port : 0);
    char url[120] = "";
    if (st)
        snprintf(url, sizeof url, "vnc://%s:%d", st->bind, st->port);
    printf(",\"url\":");
    js(url);
    printf(",\"pid\":%d", st ? (int)st->pid : 0);
    printf(",\"tailnet\":");
    js(tip);
    printf(",\"problem\":");
    js(problem);
    printf(",");
    print_outputs_json();
    printf("}\n");
}
