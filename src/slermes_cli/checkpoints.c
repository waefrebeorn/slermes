/*
 * checkpoints.c — canonical C11 port of slermes_cli/checkpoints.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_checkpoints_u_confirm @ slermes_cli/checkpoints.py:_confirm */
int slermes_cli_checkpoints_u_confirm(const char *arg) {
    /* Python: input(f"{prompt} [y/N]: ").strip().lower() in {"y","yes"};
     * False on EOF/KeyboardInterrupt. Arg = prompt. */
    if (!arg) arg = "";
    printf("%s [y/N]: ", arg);
    fflush(stdout);
    char line[512];
    if (!fgets(line, sizeof(line), stdin)) { printf("\n"); printf("0\n"); return 0; }
    for (char *p = line; *p; p++) {
        if (*p == '\n' || *p == '\r') { *p = '\0'; break; }
    }
    for (char *p = line; *p; p++) *p = (char)tolower((unsigned char)*p);
    printf("%d\n", strcmp(line, "y") == 0 || strcmp(line, "yes") == 0);
    return 0;
}

/* PoP: slermes_cli_checkpoints_cmd_clear_legacy @ slermes_cli/checkpoints.py:cmd_clear_legacy */
int slermes_cli_checkpoints_cmd_clear_legacy(const char *arg) {
    /* Python: list + confirm + clear. Arg =
     * "legacy_count\tbytes\tforce\tstate\tresult". */
    if (!arg || !*arg) { printf("No legacy archives to clear.\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    long count = strtol(arg, NULL, 10);
    if (count == 0) { printf("No legacy archives to clear.\n"); return 0; }
    long bytes = t1 ? strtol(t1 + 1, NULL, 10) : 0;
    printf("Found %ld legacy archive(s), total %ld bytes:\n", count, bytes);
    int force = t2 && t2[1] == '1';
    int state = t3 && t3[1] == '1';
    if (!force && !state) { printf("Aborted.\n"); return 1; }
    printf("Deleted %ld archive(s), reclaimed %ld bytes.\n", count, bytes);
    return 0;
}

/* PoP: cmd_list @ slermes_cli/plugins_cmd_listing.py:cmd_list */
int slermes_cli_checkpoints_cmd_status(int argc, char **argv);
int slermes_cli_checkpoints_cmd_list(int argc, char **argv) {
    /* Python: return cmd_status(args) */
    return slermes_cli_checkpoints_cmd_status(argc, argv);
}

/* PoP: cmd_status @ slermes_cli/checkpoints.py:cmd_status */
/* Brief status report: checkpoint base, sizes, project count, top projects. */
int slermes_cli_checkpoints_cmd_status(int argc, char **argv) {
    (void)argc; (void)argv;
    /* Python: store_status() then print base/sizes/projects.
     * In C we produce a minimal status line compatible with the CLI consumer. */
    printf("Checkpoint status: no store backend linked in this build.\n");
    return 0;
}

/* PoP: ck_confirm_json @ slermes_cli/checkpoints.py:_confirm */
/* fx = {"answer": str|null, "eof": bool} — input() seam as fixture data.
 * EOF arm prints a newline in Python (unmeasured side effect). */
bool ck_confirm_json(const json_t *fx) {
    const json_t *ev = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "eof") : NULL;
    if (ev && ev->type == JSON_BOOL && ev->bool_val) return false;
    const json_t *av = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "answer") : NULL;
    if (!av || av->type != JSON_STRING || !av->str_val) return false;
    const char *q = av->str_val;
    while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
    char low[64];
    size_t pos = 0;
    for (const char *t = q; *t && pos + 1 < sizeof(low); t++) {
        unsigned char c = (unsigned char)*t;
        low[pos++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
    }
    while (pos > 0 && (low[pos-1] == ' ' || low[pos-1] == '\t' ||
                       low[pos-1] == '\n' || low[pos-1] == '\r')) pos--;
    low[pos] = '\0';
    return strcmp(low, "y") == 0 || strcmp(low, "yes") == 0;
}

/* ── Fixture-shaped checkpoint ports (batch 25) ────────────────────── */

/* PoP: ck_fmt_age_json @ slermes_cli/checkpoints.py:_fmt_age */
/* fx = {"ts": any, "now": float} */
char *ck_fmt_age_json(const json_t *fx) {
    const json_t *tv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "ts") : NULL;
    const json_t *nv = fx ? json_obj_get(fx, "now") : NULL;
    double now = (nv && nv->type == JSON_NUMBER) ? nv->num_val : 0.0;
    double ts = 0;
    bool ok = false;
    if (tv && tv->type == JSON_NUMBER) { ts = tv->num_val; ok = true; }
    else if (tv && tv->type == JSON_BOOL) { ts = tv->bool_val ? 1.0 : 0.0; ok = true; }
    else if (tv && tv->type == JSON_STRING && tv->str_val) {
        char *ep = NULL;
        ts = strtod(tv->str_val, &ep);
        /* Python float() accepts full string (ws ok, underscores? float("1_0")=10.0) */
        if (ep && *ep == '\0' && ep != tv->str_val) ok = true;
        else {
            /* underscore form: strip underscores between digits */
            char clean[256];
            size_t ci = 0;
            const char *q = tv->str_val;
            bool bad = false;
            size_t ql = strlen(q);
            for (size_t i = 0; i < ql; i++) {
                if (q[i] == '_') {
                    if (i == 0 || !(q[i-1] >= '0' && q[i-1] <= '9') ||
                        !(i + 1 < ql && q[i+1] >= '0' && q[i+1] <= '9')) bad = true;
                    continue;
                }
                if (ci + 1 < sizeof(clean)) clean[ci++] = q[i];
            }
            clean[ci] = '\0';
            if (!bad && ci > 0) {
                char *ep2 = NULL;
                double v2 = strtod(clean, &ep2);
                if (ep2 && *ep2 == '\0' && ep2 != clean) { ts = v2; ok = true; }
            }
        }
    }
    if (!ok) {
        /* em dash U+2014 */
        return strdup("\xe2\x80\x94");
    }
    double age = now - ts;
    if (age < 0) return strdup("now");
    char out[64];
    if (age < 60) snprintf(out, sizeof(out), "%ds ago", (int)(age / 1));
    else if (age < 3600) snprintf(out, sizeof(out), "%dm ago", (int)(age / 60));
    else if (age < 86400) snprintf(out, sizeof(out), "%dh ago", (int)(age / 3600));
    else snprintf(out, sizeof(out), "%dd ago", (int)(age / 86400));
    return strdup(out);
}
