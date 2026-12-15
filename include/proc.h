#ifndef SCREENCTL_PROC_H
#define SCREENCTL_PROC_H

#include <stddef.h>

int run_capture(char *const argv[], char *out, size_t n, int timeout_ms);

#endif
