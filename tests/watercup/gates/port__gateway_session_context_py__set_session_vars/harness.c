/* gate: port__gateway_session_context_py__set_session_vars — traced copy of set_session_vars (void) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include "watercup.h"
#include "slermes_json.h"

static const char *fx_str(json_t *fx, const char *key) {
    const json_t *v = fx ? json_obj_get(fx, key) : NULL;
    return (v && v->type == JSON_STRING && v->str_val) ? v->str_val : NULL;
}


extern void set_session_vars(const char *platform, const char *chat_id,
                       const char *chat_name, const char *thread_id,
                       const char *user_id, const char *user_name,
                       const char *session_key);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s set_session_vars <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("set_session_vars");
        /* Fixture {"platform":..,"chat_id":..,...}: clear the
         * 7 env vars, call the port, read back via getenv
         * (NULL -> ""), mirroring the twin's get_session_env. */
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        const char *names[7] = {"HERMES_SESSION_PLATFORM", "HERMES_SESSION_CHAT_ID",
                                "HERMES_SESSION_CHAT_NAME", "HERMES_SESSION_THREAD_ID",
                                "HERMES_SESSION_USER_ID", "HERMES_SESSION_USER_NAME",
                                "HERMES_SESSION_KEY"};
        for (int k = 0; k < 7; k++) unsetenv(names[k]);
        set_session_vars(fx_str(fx, "platform") ? fx_str(fx, "platform") : "",
                         fx_str(fx, "chat_id") ? fx_str(fx, "chat_id") : "",
                         fx_str(fx, "chat_name") ? fx_str(fx, "chat_name") : "",
                         fx_str(fx, "thread_id") ? fx_str(fx, "thread_id") : "",
                         fx_str(fx, "user_id") ? fx_str(fx, "user_id") : "",
                         fx_str(fx, "user_name") ? fx_str(fx, "user_name") : "",
                         fx_str(fx, "session_key") ? fx_str(fx, "session_key") : "");
        char pack[1024];
        pack[0] = '\0';
        for (int k = 0; k < 7; k++) {
            const char *v = getenv(names[k]);
            if (k) strcat(pack, "|");
            strcat(pack, v ? v : "");
        }
        WCUP_VALSTR(pack);
        free(err);
        if (fx) json_free(fx);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("set_session_vars");
    }
    return 0;
}
