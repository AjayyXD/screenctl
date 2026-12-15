#ifndef SCREENCTL_UTIL_H
#define SCREENCTL_UTIL_H

#include <stddef.h>

long long now_ms(void);
void msleep(int ms);

/* names that come back from hyprctl are re-validated before they are reused in an argument */
int valid_name(const char *s);
int valid_ipv4(const char *s);

/* looks name up in $PATH; on success the full path is written to out */
int find_bin(const char *name, char *out, size_t n);

#endif
