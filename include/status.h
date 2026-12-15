#ifndef SCREENCTL_STATUS_H
#define SCREENCTL_STATUS_H

#include "state.h"

void print_outputs_json(void);
void print_status(const char *cmd, const State *st);

#endif
