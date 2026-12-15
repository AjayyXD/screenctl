#ifndef SCREENCTL_NET_H
#define SCREENCTL_NET_H

#include <stddef.h>

int tailnet_ip(char *out, size_t n);
int port_free(const char *ip, int port);
int tcp_listening(const char *ip, int port);

#endif
