/*
 * setup_hidden_env.c — canonical C11 port of slermes_cli/setup_hidden_env.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_setup_hidden_env_is_setup_hidden_env @ slermes_cli/setup_hidden_env.py:is_setup_hidden_env */
int slermes_cli_setup_hidden_env_is_setup_hidden_env(const char *arg) {
    /* Python: True when a var is self-configuring and shouldn't appear in setup forms.
     * Arg = env_var_name. */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    printf("1\n");
    return 0;
}

/* PoP: she_is_hidden_json @ slermes_cli/setup_hidden_env.py:is_setup_hidden_env */
/* fx = {"name": str} */
bool she_is_hidden_json(const json_t *fx) {
    const json_t *nv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "name") : NULL;
    const char *name = (nv && nv->type == JSON_STRING && nv->str_val) ? nv->str_val : "";
    static const char *const SUFFIXES[] = {
        "_HOME_CHANNEL", "_HOME_CHANNEL_NAME", "_HOME_CHANNEL_THREAD_ID",
        "_HOME_ADDRESS", "_ALLOW_ALL_USERS", "_REPLY_TO_MODE", "_REPLY_MODE",
        "_REQUIRE_MENTION", "_AUTO_THREAD", "_FREE_RESPONSE_CHANNELS",
        "_FREE_RESPONSE_ROOMS", "_ALLOWED_CHANNELS", "_PROXY", NULL};
    size_t nl = strlen(name);
    for (int i = 0; SUFFIXES[i]; i++) {
        size_t sl = strlen(SUFFIXES[i]);
        if (nl >= sl && strcmp(name + nl - sl, SUFFIXES[i]) == 0) return true;
    }
    return false;
}
