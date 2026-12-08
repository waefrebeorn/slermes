/*
 * model_setup_flows_common.c — C home for upstream Hermes hermes_cli/model_setup_flows_common.py.
 * PoP: msf_prompt_auth_credentials_choice @ hermes_cli/model_setup_flows_common.py:_prompt_auth_credentials_choice
 * PoP: msf_oauth_gate @ hermes_cli/model_setup_flows_common.py:_oauth_gate
 *
 * Interactive prompting is injected by the caller (fixture): the curses
 * index and the numbered-prompt answer arrive as parameters, exactly like
 * the w16 zai port's injected picker result.
 */
#include "hermes_json.h"
#include <stddef.h>
#include <string.h>

const char *msf_prompt_auth_credentials_choice(long curses_idx, const char *ask_raw) {
    static const char *names[] = {"use", "reauth", "cancel"};
    if (curses_idx >= 0) {
        if (curses_idx > 2) return NULL;
        return names[curses_idx];
    }
    if (ask_raw && strcmp(ask_raw, "2") == 0) return "reauth";
    if (ask_raw && strcmp(ask_raw, "3") == 0) return "cancel";
    return "use";
}

static void msf_ev_push(json_node_t *events, json_node_t *ev) {
    json_array_append(events, ev);
}

/* Returns 1 proceed, 0 stop, -1 index error. Appends login/choice events. */
int msf_oauth_gate(json_node_t *events, int logged_in, int login_ok,
                   long curses_idx, const char *ask_raw,
                   int has_recheck, int recheck_ok,
                   const char *label) {
    if (!logged_in) {
        json_node_t *ev = json_new_array();
        json_array_append(ev, json_new_string("login"));
        json_array_append(ev, json_new_string(label));
        msf_ev_push(events, ev);
        return login_ok ? 1 : 0;
    }
    const char *choice = msf_prompt_auth_credentials_choice(curses_idx, ask_raw);
    if (!choice) return -1;
    {
        json_node_t *ev = json_new_array();
        json_array_append(ev, json_new_string("choice"));
        json_array_append(ev, json_new_string(choice));
        msf_ev_push(events, ev);
    }
    if (strcmp(choice, "cancel") == 0) return 0;
    if (strcmp(choice, "reauth") == 0) {
        json_node_t *ev = json_new_array();
        json_array_append(ev, json_new_string("login"));
        json_array_append(ev, json_new_string(label));
        json_array_append(ev, json_new_string("force"));
        msf_ev_push(events, ev);
        if (!login_ok) return 0;
        if (has_recheck && !recheck_ok) return 0;
    }
    return 1;
}
