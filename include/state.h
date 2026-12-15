#ifndef SCREENCTL_STATE_H
#define SCREENCTL_STATE_H

#include <sys/types.h>

typedef struct
{
    pid_t pid;
    int port, fps, cursor;
    char mode[12], output[64], created[64], bind[48], size[24], pos[12];
} State;

void state_save(const State *s);
int state_load(State *s);
int state_live(State *s);
void stop_wayvnc(pid_t pid);
void do_stop(const State *s);

#endif
