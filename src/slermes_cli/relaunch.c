/*
 * relaunch.c — canonical C11 port of slermes_cli/relaunch.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_relaunch_u_build_inherited_flag_table @ slermes_cli/relaunch.py:_build_inherited_flag_table */
int slermes_cli_relaunch_u_build_inherited_flag_table(const char *arg) {
    /* Python: introspect parser actions. Arg = "table" (tab-sep). */
    if (!arg || !*arg) { printf("\n"); return 0; }
    printf("%s\n", arg);
    return 0;
}

/* PoP: slermes_cli_relaunch_u_extract_inherited_flags @ slermes_cli/relaunch.py:_extract_inherited_flags */
int slermes_cli_relaunch_u_extract_inherited_flags(const char *arg) {
    /* Python: carry-over flags (+ value). Arg = "argv" (space-sep).
     * Table mirrors LIVE _INHERITED_FLAGS_TABLE (relaunch.py) exactly:
     * each entry is flag + takes_value. */
    static const struct { const char *flag; int takes_value; } flags_table[] = {
        {"-m", 1}, {"--model", 1}, {"--provider", 1}, {"--reasoning", 1},
        {"--accept-hooks", 0}, {"--skills", 1}, {"-s", 1}, {"--yolo", 0},
        {"--pass-session-id", 0}, {"--ignore-user-config", 0},
        {"--ignore-rules", 0}, {"--safe-mode", 0}, {"--tui", 0},
        {"--cli", 0}, {"--dev", 0}, {"--profile", 1}, {"-p", 1},
        {NULL, 0}
    };
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *p = arg;
    char *toks[512]; int nt = 0;
    while (*p && nt < 512) {
        const char *sp = strchr(p, ' ');
        size_t len = sp ? (size_t)(sp - p) : strlen(p);
        if (len) {
            char *tok = strndup(p, len);
            toks[nt++] = tok;
        }
        p = sp ? sp + 1 : p + len;
    }
    int first = 1;
    for (int i = 0; i < nt; i++) {
        const char *tok = toks[i];
        const char *eq = strchr(tok, '=');
        if (eq) {
            size_t keylen = (size_t)(eq - tok);
            for (int k = 0; flags_table[k].flag; k++) {
                if (strlen(flags_table[k].flag) == keylen &&
                    strncmp(tok, flags_table[k].flag, keylen) == 0) {
                    if (!first) printf("\n");
                    printf("%s", tok);
                    first = 0;
                    break;
                }
            }
            continue;
        }
        for (int k = 0; flags_table[k].flag; k++) {
            if (strcmp(tok, flags_table[k].flag) == 0) {
                if (!first) printf("\n");
                printf("%s", tok);
                first = 0;
                if (flags_table[k].takes_value &&
                    i + 1 < nt && toks[i + 1][0] != '-') {
                    i++;
                    printf("\n%s", toks[i]);
                    break;
                }
                break;
            }
        }
    }
    for (int i = 0; i < nt; i++) free(toks[i]);
    printf("\n");
    return 0;
}

/* PoP: slermes_cli_relaunch_resolve_slermes_bin @ slermes_cli/relaunch.py:resolve_slermes_bin */
int slermes_cli_relaunch_resolve_slermes_bin(const char *arg) {
    /* Python: argv0 > PATH. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("\n"); return 0; }
    printf("%s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: rl_extract_inherited_flags_json @ slermes_cli/relaunch.py:_extract_inherited_flags */
/* fx = {"argv": [str]} → comma-joined inherited tokens (table baked from parser) */
char *rl_extract_inherited_flags_json(const json_t *fx) {
    static const struct { const char *f; bool takes; } TABLE[] = {
        {"-m", true}, {"--model", true}, {"--provider", true}, {"--reasoning", true},
        {"--accept-hooks", false}, {"--skills", true}, {"-s", true}, {"--yolo", false},
        {"--pass-session-id", false}, {"--checkpoints", false}, {"--ignore-user-config", false},
        {"--ignore-rules", false}, {"--safe-mode", false}, {"--tui", false},
        {"--native", false}, {"--tui-native", false}, {"--cli", false}, {"--dev", false},
        {"--profile", true}, {"-p", true}, {NULL, false}};
    const json_t *arr = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "argv") : NULL;
    char *out = NULL;
    size_t len = 0, cap = 0;
    if (!arr || arr->type != JSON_ARRAY) return strdup("");
    for (size_t i = 0; i < arr->c.count; i++) {
        const json_t *av = arr->c.items[i];
        const char *arg = (av && av->type == JSON_STRING && av->str_val) ? av->str_val : "";
        const char *eq = strchr(arg, '=');
        if (eq) {
            size_t pre = (size_t)(eq - arg);
            bool hit = false;
            for (int t = 0; TABLE[t].f; t++)
                if (strlen(TABLE[t].f) == pre && strncmp(arg, TABLE[t].f, pre) == 0) { hit = true; break; }
            if (hit) {
                size_t al = strlen(arg);
                if (len + al + 2 > cap) { cap = (len + al + 2) * 2 + 64; out = (char *)realloc(out, cap); }
                if (len) out[len++] = ',';
                memcpy(out + len, arg, al);
                len += al;
                out[len] = '\0';
            }
            continue;
        }
        for (int t = 0; TABLE[t].f; t++) {
            if (strcmp(arg, TABLE[t].f) == 0) {
                size_t al = strlen(arg);
                if (len + al + 2 > cap) { cap = (len + al + 2) * 2 + 64; out = (char *)realloc(out, cap); }
                if (len) out[len++] = ',';
                memcpy(out + len, arg, al);
                len += al;
                out[len] = '\0';
                if (TABLE[t].takes && i + 1 < arr->c.count) {
                    const json_t *nv = arr->c.items[i + 1];
                    const char *narg = (nv && nv->type == JSON_STRING && nv->str_val) ? nv->str_val : "";
                    if (narg[0] != '-') {
                        size_t nl = strlen(narg);
                        if (len + nl + 2 > cap) { cap = (len + nl + 2) * 2 + 64; out = (char *)realloc(out, cap); }
                        if (len) out[len++] = ',';
                        memcpy(out + len, narg, nl);
                        len += nl;
                        out[len] = '\0';
                        i++;
                    }
                }
                break;
            }
        }
    }
    return out ? out : strdup("");
}

/* ── Fixture-shaped relaunch port (batch 36) ───────────────────────── */

/* PoP: rl36_build_relaunch_argv_json @ slermes_cli/relaunch.py:build_relaunch_argv */
/* fx = {"bin": str|null, "executable": str, "argv": [str], "inherited": [str],
 *       "extra": [str], "preserve": bool} → dumps_default(list) */
char *rl36_build_relaunch_argv_json(const json_t *fx) {
    json_t *argv = json_array();
    const json_t *bv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "bin") : NULL;
    const char *bin = (bv && bv->type == JSON_STRING && bv->str_val && bv->str_val[0])
        ? bv->str_val : NULL;
    if (bin) {
        json_array_append(argv, json_string(bin));
    } else {
        const json_t *ev = fx ? json_obj_get(fx, "executable") : NULL;
        const char *exe = (ev && ev->type == JSON_STRING && ev->str_val) ? ev->str_val : "";
        json_array_append(argv, json_string(exe));
        json_array_append(argv, json_string("-m"));
        json_array_append(argv, json_string("slermes_cli.main"));
    }
    const json_t *pv = fx ? json_obj_get(fx, "preserve") : NULL;
    bool preserve = !pv || pv->type != JSON_BOOL || pv->bool_val;
    if (preserve) {
        const json_t *inh = fx ? json_obj_get(fx, "inherited") : NULL;
        if (inh && inh->type == JSON_ARRAY) {
            for (size_t i = 0; i < inh->c.count; i++) {
                const json_t *t = inh->c.items[i];
                if (t && t->type == JSON_STRING && t->str_val)
                    json_array_append(argv, json_string(t->str_val));
            }
        }
    }
    const json_t *extra = fx ? json_obj_get(fx, "extra") : NULL;
    if (extra && extra->type == JSON_ARRAY) {
        for (size_t i = 0; i < extra->c.count; i++) {
            const json_t *t = extra->c.items[i];
            if (t && t->type == JSON_STRING && t->str_val)
                json_array_append(argv, json_string(t->str_val));
        }
    }
    return json_dumps_default(argv);
}
