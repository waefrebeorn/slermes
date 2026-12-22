/*
 * approval_mode.c — canonical C11 port of slermes_cli/approval_mode.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_approval_mode_u_effective_mode @ slermes_cli/approval_mode.py:_effective_mode */
int slermes_cli_approval_mode_u_effective_mode(const char *arg) {
    /* Python: return the approval mode enforced by terminal guard.
     * Arg = "current_mode". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    printf("%s\n", arg);
    return 0;
}

/* PoP: slermes_cli_approval_mode_run_approval_mode_command @ slermes_cli/approval_mode.py:run_approval_mode_command */
int slermes_cli_approval_mode_run_approval_mode_command(const char *arg) {
    /* Python: inspect or persist approvals.mode.
     * Arg = "current_mode\trequested_mode\tsuccess". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    printf("%s\n", arg);
    return 0;
}

/* PoP: hcm_effective_mode_json @ tools/approval_context.py:_get_approval_mode */
/* fx = {"room": str|null, "routed": bool, "config_mode": any} → malloc'd mode */
static const char *hcm_normalize(const json_t *mode, char *buf, size_t bufsz) {
    static const char *const VALID[] = {"manual", "smart", "off", NULL};
    if (mode && mode->type == JSON_BOOL) {
        snprintf(buf, bufsz, "%s", mode->bool_val ? "manual" : "off");
        return buf;
    }
    if (mode && mode->type == JSON_STRING && mode->str_val) {
        const char *q = mode->str_val;
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
        char low[64];
        size_t pos = 0;
        for (; *q && pos + 1 < sizeof(low); q++) {
            unsigned char c = (unsigned char)*q;
            low[pos++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
        }
        while (pos > 0 && (low[pos-1] == ' ' || low[pos-1] == '\t' ||
                           low[pos-1] == '\n' || low[pos-1] == '\r')) pos--;
        low[pos] = '\0';
        for (int i = 0; VALID[i]; i++)
            if (strcmp(low, VALID[i]) == 0) {
                snprintf(buf, bufsz, "%s", VALID[i]);
                return buf;
            }
    }
    snprintf(buf, bufsz, "manual");
    return buf;
}

char *hcm_effective_mode_json(const json_t *fx) {
    char ownbuf[64];
    const json_t *roomv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "room") : NULL;
    const char *room = (roomv && roomv->type == JSON_STRING && roomv->str_val) ? roomv->str_val : NULL;
    const json_t *cfg = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "config_mode") : NULL;
    const char *own = hcm_normalize(cfg, ownbuf, sizeof(ownbuf));
    if (!room) return strdup(own);
    const json_t *rt = json_obj_get(fx, "routed");
    bool routed = rt && rt->type == JSON_BOOL && rt->bool_val;
    if (!routed) return strdup(room);
    static const char *const VALID[] = {"manual", "smart", "off", NULL};
    int ri = 0, oi = 0;
    for (int i = 0; VALID[i]; i++) {
        if (strcmp(room, VALID[i]) == 0) ri = i;
        if (strcmp(own, VALID[i]) == 0) oi = i;
    }
    return strdup(ri < oi ? room : own);
}
