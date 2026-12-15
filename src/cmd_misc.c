#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "commands.h"
#include "hypr.h"
#include "json.h"
#include "net.h"
#include "proc.h"
#include "state.h"
#include "status.h"
#include "util.h"

int cmd_stop(void)
{
    State cur;
    if (state_live(&cur))
        do_stop(&cur);
    print_status("stop", NULL);
    return 0;
}

int cmd_status(void)
{
    State cur;
    if (state_live(&cur))
        print_status("status", &cur);
    else
        print_status("status", NULL);
    return 0;
}

int cmd_outputs(void)
{
    printf("{\"ok\":true,\"cmd\":\"outputs\",");
    print_outputs_json();
    printf("}\n");
    return 0;
}

int cmd_doctor(void)
{
    char bin[300], ver[200] = "", tip[48] = "", wl[80], sig[160];
    const char *w = getenv("WAYLAND_DISPLAY"), *h = getenv("HYPRLAND_INSTANCE_SIGNATURE");
    snprintf(wl, sizeof wl, "%s", w ? w : "");
    snprintf(sig, sizeof sig, "%s", h ? h : "");
    int has_wv = find_bin("wayvnc", bin, sizeof bin);
    printf("{\"ok\":true,\"cmd\":\"doctor\",\"wayvnc\":");
    js(has_wv ? bin : "");
    if (has_wv)
    {
        char *a[] = {"wayvnc", "--version", NULL};
        run_capture(a, ver, sizeof ver, 2000);
        ver[strcspn(ver, "\n")] = 0;
    }
    printf(",\"wayvnc_version\":");
    js(ver);
    printf(",\"hyprctl\":");
    js(find_bin("hyprctl", bin, sizeof bin) ? bin : "");
    printf(",\"tailscale\":");
    js(find_bin("tailscale", bin, sizeof bin) ? bin : "");
    int has_tip = tailnet_ip(tip, sizeof tip);
    printf(",\"tailnet\":");
    js(tip);
    printf(",\"wayland_display\":");
    js(wl);
    printf(",\"hyprland_signature\":");
    js(sig);
    Mon m[16];
    int nm = get_monitors(m, 16);
    printf(",\"hyprland_reachable\":%s,\"outputs\":%d", nm >= 0 ? "true" : "false", nm > 0 ? nm : 0);
    int ready = has_wv && find_bin("hyprctl", bin, sizeof bin) && has_tip && nm >= 0;
    printf(",\"ready\":%s}\n", ready ? "true" : "false");
    return 0;
}
