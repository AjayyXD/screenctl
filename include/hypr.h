#ifndef SCREENCTL_HYPR_H
#define SCREENCTL_HYPR_H

typedef struct
{
    char name[64];
    int w, h, x, y, focused, headless;
    double scale;
} Mon;

int get_monitors(Mon *m, int max);
int hypr_ok(char *const argv[]);
void remove_headless(const char *name);

#endif
