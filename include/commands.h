#ifndef SCREENCTL_COMMANDS_H
#define SCREENCTL_COMMANDS_H

int cmd_start(int argc, char **argv);
int cmd_stop(void);
int cmd_status(void);
int cmd_outputs(void);
int cmd_doctor(void);

#endif
