#ifndef SCREENCTL_ENV_H
#define SCREENCTL_ENV_H

/* runtime paths, filled in by setup_env() */
extern char g_runtime[160], g_dir[200], g_state[240], g_log[240];

/* finds the Wayland/Hyprland session so screenctl works from a plain SSH login */
void setup_env(void);

#endif
