#ifndef SHELL_H
#define SHELL_H

#include "types.h"

void shell_init(void);
void shell_run(void);
void shell_execute_command(char *cmd_line);

#endif /* SHELL_H */
