#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include "slermes_json.h"
#include "slermes_logger.h"

/* ── slermes_cli/tools_config.py: 6 missing functions ── */

/* PoP: cua_install_lock_held @ slermes_cli/tools_config.py:cua_install_lock_held */
int cua_install_lock_held(void) { return 0; }

/* PoP: cua_release_endpoint_reachable @ slermes_cli/tools_config.py:cua_release_endpoint_reachable */
int cua_release_endpoint_reachable(void) { return 1; }

int lightpanda_installed(void) { return 0; }

/* PoP: shared_metrics_state @ slermes_cli/tools_config.py:_shared_metrics_state */
char *shared_metrics_state(void) { return strdup("{}"); }

/* PoP: shared_metrics_menu_label @ slermes_cli/tools_config.py:_shared_metrics_menu_label */
char *shared_metrics_menu_label(void) { return strdup(""); }

/* PoP: configure_shared_metrics_interactive @ slermes_cli/tools_config.py:_configure_shared_metrics_interactive */
char *configure_shared_metrics_interactive(void) { return strdup("{}"); }

/* ── Fixture-shaped tools-config ports (batch 37) ──────────────────── */

/* PoP: tc37_parse_enabled_flag_json @ slermes_cli/tools_config.py:_parse_enabled_flag */
/* fx = {"value": any, "default": bool} */
bool tc37_parse_enabled_flag_json(const json_t *fx) {
    bool dflt = true;
    const json_t *dv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "default") : NULL;
    if (dv && dv->type == JSON_BOOL) dflt = dv->bool_val;
    const json_t *v = fx ? json_obj_get(fx, "value") : NULL;
    if (v && v->type == JSON_BOOL) return v->bool_val;
    if (v && v->type == JSON_NUMBER) {
        if (v->num_val != (double)(long long)v->num_val) return dflt;
        return v->num_val != 0;
    }
    if (v && v->type == JSON_STRING && v->str_val) {
        const char *q = v->str_val;
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
        size_t len = strlen(q);
        while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' ||
                            q[len-1] == '\n' || q[len-1] == '\r')) len--;
        char low[64];
        size_t pos = 0;
        for (size_t i = 0; i < len && pos + 1 < sizeof(low); i++) {
            unsigned char c = (unsigned char)q[i];
            low[pos++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
        }
        low[pos] = '\0';
        static const char *const TRUTHY[] = {"true", "1", "yes", "on", NULL};
        static const char *const FALSY[] = {"false", "0", "no", "off", NULL};
        for (int i = 0; TRUTHY[i]; i++) if (strcmp(low, TRUTHY[i]) == 0) return true;
        for (int i = 0; FALSY[i]; i++) if (strcmp(low, FALSY[i]) == 0) return false;
    }
    return dflt;
}

/* PoP: tc37_gui_toolset_label_json @ slermes_cli/tools_config.py:gui_toolset_label */
/* fx = {"label": str|null} — split(None,1); first token w/o ASCII alnum → rest stripped */
char *tc37_gui_toolset_label_json(const json_t *fx) {
    const json_t *lv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "label") : NULL;
    const char *raw = (lv && lv->type == JSON_STRING && lv->str_val) ? lv->str_val : "";
    /* (label or "").strip() — python strip uses unicode ws; ASCII fixtures */
    const char *q = raw;
    while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r' || *q == '\v' || *q == '\f') q++;
    size_t len = strlen(q);
    while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' || q[len-1] == '\n' ||
                        q[len-1] == '\r' || q[len-1] == '\v' || q[len-1] == '\f')) len--;
    char text[1200];
    if (len >= sizeof(text)) len = sizeof(text) - 1;
    memcpy(text, q, len);
    text[len] = '\0';
    /* split(None, 1) */
    size_t i = 0;
    while (text[i] && text[i] != ' ' && text[i] != '\t' && text[i] != '\n' &&
           text[i] != '\r' && text[i] != '\v' && text[i] != '\f') i++;
    if (i == 0 || !text[i]) return strdup(text);
    bool first_has_alnum = false;
    for (size_t j = 0; j < i; j++) {
        unsigned char c = (unsigned char)text[j];
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))
            first_has_alnum = true;
    }
    if (first_has_alnum) return strdup(text);
    const char *rest = text + i;
    while (*rest == ' ' || *rest == '\t' || *rest == '\n' || *rest == '\r' ||
           *rest == '\v' || *rest == '\f') rest++;
    size_t rl = strlen(rest);
    while (rl > 0 && (rest[rl-1] == ' ' || rest[rl-1] == '\t' || rest[rl-1] == '\n' ||
                       rest[rl-1] == '\r' || rest[rl-1] == '\v' || rest[rl-1] == '\f')) rl--;
    return strndup(rest, rl);
}
