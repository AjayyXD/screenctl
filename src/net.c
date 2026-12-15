#define _GNU_SOURCE
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include "net.h"
#include "proc.h"
#include "util.h"

int tailnet_ip(char *out, size_t n)
{
    char buf[256];
    char *a[] = {"tailscale", "ip", "-4", NULL};
    if (run_capture(a, buf, sizeof buf, 3000) != 0)
        return 0;
    char *nl = strchr(buf, '\n');
    if (nl)
        *nl = 0;
    if (!valid_ipv4(buf))
        return 0;
    snprintf(out, n, "%s", buf);
    return 1;
}

int port_free(const char *ip, int port)
{
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0)
        return 0;
    int one = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
    struct sockaddr_in a;
    memset(&a, 0, sizeof a);
    a.sin_family = AF_INET;
    a.sin_port = htons((uint16_t)port);
    inet_pton(AF_INET, ip, &a.sin_addr);
    int ok = bind(fd, (struct sockaddr *)&a, sizeof a) == 0;
    close(fd);
    return ok;
}

int tcp_listening(const char *ip, int port)
{
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0)
        return 0;
    fcntl(fd, F_SETFL, O_NONBLOCK);
    struct sockaddr_in a;
    memset(&a, 0, sizeof a);
    a.sin_family = AF_INET;
    a.sin_port = htons((uint16_t)port);
    inet_pton(AF_INET, ip, &a.sin_addr);
    int ok = 0;
    if (connect(fd, (struct sockaddr *)&a, sizeof a) == 0)
        ok = 1;
    else if (errno == EINPROGRESS)
    {
        struct pollfd p = {fd, POLLOUT, 0};
        if (poll(&p, 1, 300) == 1)
        {
            int err = 0;
            socklen_t l = sizeof err;
            getsockopt(fd, SOL_SOCKET, SO_ERROR, &err, &l);
            ok = err == 0;
        }
    }
    close(fd);
    return ok;
}
