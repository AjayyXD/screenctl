/*
 * screenctl - share this laptop's screen with the phone (Hyprland + wayvnc), tailnet only.
 *
 * Same shape as musicctl: a one-shot CLI that prints exactly ONE JSON object per call, never uses a
 * shell (fork + exec with argument arrays), validates everything it is given, and is meant to be driven
 * over SSH from phone-remote. It finds the Wayland/Hyprland session by itself, so it works from a plain
 * SSH login.
 *
 *   screenctl status                          is anything shared? (also lists outputs, tailnet address, problems)
 *   screenctl start mirror [options]          share an existing screen (default: the focused one)
 *   screenctl start extend [options]          create a virtual screen next to yours and share that one
 *   screenctl stop                            stop sharing and remove the virtual screen
 *   screenctl outputs                         list the laptop's outputs
 *   screenctl doctor                          check that everything needed is installed and reachable
 *
 *   start options:
 *     --output NAME      (mirror) which output to share            default: the focused output
 *     --size WxH         (extend) virtual screen size              default: 1920x1080
 *     --pos right|left|above|below   (extend) where it sits        default: right
 *     --fps N            frame rate cap, 1-120                     default: 30
 *     --cursor | --no-cursor   draw the pointer into the stream    default: --cursor
 *     --port N           first port to try                         default: 5900 (next free one is used)
 *     --bind IP          address to listen on                      default: this laptop's tailnet IPv4
 *
 * Needs: hyprctl (Hyprland), wayvnc, tailscale (for the tailnet address).
 * Build: make        Install: sudo make install   (installs to /usr/local/bin/screenctl)
 * Exit codes: 0 ok, 1 runtime error, 2 usage error.
 */
#define _GNU_SOURCE
#include <signal.h>
#include <string.h>

#include "commands.h"
#include "env.h"
#include "json.h"

int main(int argc, char **argv)
{
    signal(SIGPIPE, SIG_IGN);
    if (argc < 2)
        return USAGE("screenctl", "usage: screenctl status|start|stop|outputs|doctor");
    setup_env();
    const char *c = argv[1];
    if (!strcmp(c, "status"))
        return cmd_status();
    if (!strcmp(c, "start"))
        return cmd_start(argc - 2, argv + 2);
    if (!strcmp(c, "stop"))
        return cmd_stop();
    if (!strcmp(c, "outputs"))
        return cmd_outputs();
    if (!strcmp(c, "doctor"))
        return cmd_doctor();
    return USAGE("screenctl", "unknown command %s", c);
}
