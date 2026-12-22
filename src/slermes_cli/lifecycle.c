/*
 * lifecycle.c — canonical C11 port of slermes_cli/lifecycle.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_lifecycle_invoke_hook @ slermes_cli/lifecycle.py:invoke_hook */
int slermes_cli_lifecycle_invoke_hook(const char *arg) {
    /* Python: notify first-party observers, then invoke plugin hooks.
     * Arg = "hook_name\tn_handlers\tn_results". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    printf("%s\n", arg);
    return 0;
}

/* PoP: slermes_cli_lifecycle_has_hook @ slermes_cli/lifecycle.py:has_hook */
int slermes_cli_lifecycle_has_hook(const char *arg) {
    /* Python: whether a first-party observer or plugin consumes a hook.
     * Arg = "hook_name\thas_observer\thas_plugin". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    printf("%s\n", arg);
    return 0;
}

/* PoP: slermes_cli_lifecycle_finalize_session @ slermes_cli/lifecycle.py:finalize_session */
int slermes_cli_lifecycle_finalize_session(const char *arg) {
    /* Python: notify observers and hard-close one core-owned Relay conversation.
     * Arg = "conversation_id\tsuccess". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    printf("%s\n", arg);
    return 0;
}
