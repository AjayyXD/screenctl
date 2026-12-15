#define _GNU_SOURCE
#include <stdlib.h>
#include <string.h>

#include "hypr.h"
#include "json.h"
#include "proc.h"
#include "util.h"

/* returns the number of outputs, or -1 if hyprctl could not be run / understood */
int get_monitors(Mon *m, int max)
{
    static char buf[131072];
    char *a[] = {"hyprctl", "-j", "monitors", NULL};
    if (run_capture(a, buf, sizeof buf, 3000) != 0)
        return -1;
    const char *p = strchr(buf, '[');
    if (!p)
        return -1;
    int n = 0;
    for (;;)
    {
        while (*p && *p != '{' && *p != ']')
            p++;
        if (*p != '{' || n >= max)
            break;
        const char *e = p;
        int depth = 0, in = 0;
        for (; *e; e++)
        {
            if (in)
            {
                if (*e == '\\' && e[1])
                    e++;
                else if (*e == '"')
                    in = 0;
                continue;
            }
            if (*e == '"')
                in = 1;
            else if (*e == '{' || *e == '[')
                depth++;
            else if (*e == '}' || *e == ']')
            {
                depth--;
                if (depth == 0)
                    break;
            }
        }
        if (!*e)
            break;
        size_t L = (size_t)(e - p + 1);
        char *obj = malloc(L + 1);
        if (!obj)
            break;
        memcpy(obj, p, L);
        obj[L] = 0;
        Mon *x = &m[n];
        memset(x, 0, sizeof *x);
        jstring(obj, "name", x->name, sizeof x->name);
        if (valid_name(x->name))
        {
            x->w = jint(obj, "width", 0);
            x->h = jint(obj, "height", 0);
            x->x = jint(obj, "x", 0);
            x->y = jint(obj, "y", 0);
            x->scale = jdbl(obj, "scale", 1.0);
            x->focused = jbool(obj, "focused");
            x->headless = !strncmp(x->name, "HEADLESS-", 9);
            n++;
        }
        free(obj);
        p = e + 1;
    }
    return n;
}

int hypr_ok(char *const argv[])
{
    char out[512];
    int rc = run_capture(argv, out, sizeof out, 4000);
    return rc == 0 && (strstr(out, "ok") || out[0] == 0);
}

void remove_headless(const char *name)
{
    if (!name[0] || !valid_name(name))
        return;
    char *a[] = {"hyprctl", "output", "remove", (char *)name, NULL};
    char out[256];
    run_capture(a, out, sizeof out, 3000);
}
