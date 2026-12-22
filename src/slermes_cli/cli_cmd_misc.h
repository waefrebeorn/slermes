#ifndef SLERMES_CLI_CMD_MISC_H
#define SLERMES_CLI_CMD_MISC_H

#include <stdbool.h>
#include <stdio.h>
#include "slermes_core_types.h"

void cmd_plugins(const char *args, agent_state_t *state);
void cmd_python(const char *args, agent_state_t *state);

#endif /* SLERMES_CLI_CMD_MISC_H */
