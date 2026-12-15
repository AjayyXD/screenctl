#define _GNU_SOURCE
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "json.h"

void js(const char *s)
{
    putchar('"');
    for (; *s; s++)
    {
        unsigned char c = (unsigned char)*s;
        if (c == '"' || c == '\\')
        {
            putchar('\\');
            putchar(c);
        }
        else if (c < 32)
            printf("\\u%04x", c);
        else
            putchar(c);
    }
    putchar('"');
}

int fail_code(int exit_code, const char *cmd, const char *code, const char *fmt, ...)
{
    char msg[600];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(msg, sizeof msg, fmt, ap);
    va_end(ap);
    printf("{\"ok\":false,\"cmd\":");
    js(cmd);
    printf(",\"error\":");
    js(code);
    printf(",\"message\":");
    js(msg);
    printf("}\n");
    return exit_code;
}

static const char *jf(const char *j, const char *key)
{
    char pat[64];
    snprintf(pat, sizeof pat, "\"%s\":", key);
    const char *p = strstr(j, pat);
    if (!p)
        return NULL;
    p += strlen(pat);
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r')
        p++;
    return p;
}

int jint(const char *j, const char *k, int def)
{
    const char *p = jf(j, k);
    if (!p)
        return def;
    char *e;
    long v = strtol(p, &e, 10);
    return e == p ? def : (int)v;
}

double jdbl(const char *j, const char *k, double def)
{
    const char *p = jf(j, k);
    if (!p)
        return def;
    char *e;
    double v = strtod(p, &e);
    return e == p ? def : v;
}

int jbool(const char *j, const char *k)
{
    const char *p = jf(j, k);
    return p && !strncmp(p, "true", 4);
}

int jstring(const char *j, const char *k, char *out, size_t n)
{
    const char *p = jf(j, k);
    if (n)
        out[0] = 0;
    if (!p || *p != '"' || !n)
        return 0;
    p++;
    size_t o = 0;
    while (*p && *p != '"' && o + 1 < n)
    {
        if (*p == '\\' && p[1])
            p++;
        out[o++] = *p++;
    }
    out[o] = 0;
    return 1;
}
