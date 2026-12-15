#ifndef SCREENCTL_JSON_H
#define SCREENCTL_JSON_H

#include <stddef.h>

/* ---- JSON out ---- */
void js(const char *s); /* prints s as a quoted, escaped JSON string */
int fail_code(int exit_code, const char *cmd, const char *code, const char *fmt, ...);
#define FAIL(cmd, code, ...) fail_code(1, cmd, code, __VA_ARGS__)
#define USAGE(cmd, ...) fail_code(2, cmd, "USAGE", __VA_ARGS__)

/* ---- tiny JSON reader (hyprctl) ---- */
int jint(const char *j, const char *k, int def);
double jdbl(const char *j, const char *k, double def);
int jbool(const char *j, const char *k);
int jstring(const char *j, const char *k, char *out, size_t n);

#endif
