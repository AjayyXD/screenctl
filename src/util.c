#define _GNU_SOURCE
#include <arpa/inet.h>
#include <ctype.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "util.h"

long long now_ms(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (long long)t.tv_sec * 1000 + t.tv_nsec / 1000000;
}

void msleep(int ms)
{
    struct timespec ts = {ms / 1000, (long)(ms % 1000) * 1000000L};
    nanosleep(&ts, NULL);
}

/* names that come back from hyprctl are re-validated before they are reused in an argument */
int valid_name(const char *s)
{
    size_t l = strlen(s);
    if (l < 1 || l > 63 || !isalnum((unsigned char)s[0]))
        return 0;
    for (size_t i = 0; i < l; i++)
    {
        unsigned char c = (unsigned char)s[i];
        if (!(isalnum(c) || c == '.' || c == '_' || c == '-'))
            return 0;
    }
    return 1;
}

int valid_ipv4(const char *s)
{
    struct in_addr a;
    return inet_pton(AF_INET, s, &a) == 1;
}

int find_bin(const char *name, char *out, size_t n)
{
    const char *path = getenv("PATH");
    if (!path)
        return 0;
    char *copy = strdup(path), *save = NULL;
    if (!copy)
        return 0;
    int found = 0;
    for (char *d = strtok_r(copy, ":", &save); d && !found; d = strtok_r(NULL, ":", &save))
    {
        snprintf(out, n, "%s/%s", *d ? d : ".", name);
        if (access(out, X_OK) == 0)
            found = 1;
    }
    free(copy);
    return found;
}
