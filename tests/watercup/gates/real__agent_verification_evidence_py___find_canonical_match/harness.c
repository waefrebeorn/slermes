/* gate: _find_canonical_match
 * Wired harness: calls verify_find_canonical_match
 * (verification_evidence.c) with fixture command/commands/
 * exit_code (absent -> ""/[]/0, like the twin's `or` folds).
 * The previous harness echoed the fixture expected field.
 * Renders str(tuple) like the twin: (canonical, trailing, status)
 * with Python repr() quoting, or None.
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
#include "verification_evidence.h"

static void apnd(char *buf, size_t bufsz, size_t *off, const char *s) {
    if (*off >= bufsz - 1) return;
    int w = snprintf(buf + *off, bufsz - *off, "%s", s);
    if (w > 0) *off += (size_t)w;
}

static void apnd_py_repr(char *buf, size_t bufsz, size_t *off, const char *s) {
    int has_sq = strchr(s, '\'') != NULL;
    int has_dq = strchr(s, '"') != NULL;
    char q = (has_sq && !has_dq) ? '"' : '\'';
    char tmp[8];
    tmp[0] = q; tmp[1] = '\0';
    apnd(buf, bufsz, off, tmp);
    for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
        if (*p == 92) apnd(buf, bufsz, off, "\\\\");
        else if (*p == (unsigned char)q) { tmp[0] = 92; tmp[1] = q; tmp[2] = '\0'; apnd(buf, bufsz, off, tmp); }
        else if (*p == 10) apnd(buf, bufsz, off, "\\n");
        else if (*p == 13) apnd(buf, bufsz, off, "\\r");
        else if (*p == 9) apnd(buf, bufsz, off, "\\t");
        else if (*p < 32 || *p == 127) {
            snprintf(tmp, sizeof(tmp), "\\x%02x", *p);
            apnd(buf, bufsz, off, tmp);
        } else {
            tmp[0] = (char)*p; tmp[1] = '\0';
            apnd(buf, bufsz, off, tmp);
        }
    }
    tmp[0] = q; tmp[1] = '\0';
    apnd(buf, bufsz, off, tmp);
}

static char *xstrdup2(const char *s) {
    size_t ln = strlen(s) + 1;
    char *p = malloc(ln);
    if (p) memcpy(p, s, ln);
    return p;
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_find_canonical_match");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        const json_t *cv = fx ? json_obj_get(fx, "command") : NULL;
        const char *command = (cv && cv->type == JSON_STRING && cv->str_val) ? cv->str_val : "";
        const json_t *cmds = fx ? json_obj_get(fx, "commands") : NULL;
        int nc = 0;
        char **canonicals = NULL;
        if (cmds && cmds->type == JSON_ARRAY) {
            nc = (int)json_len(cmds);
            if (nc > 0) {
                canonicals = malloc((size_t)nc * sizeof(char *));
                if (canonicals) {
                    for (int t = 0; t < nc; t++) {
                        const json_t *e = json_get(cmds, t);
                        const char *ts = (e && e->type == JSON_STRING && e->str_val) ? e->str_val : "";
                        canonicals[t] = xstrdup2(ts);
                    }
                }
            }
        }
        const json_t *ev = fx ? json_obj_get(fx, "exit_code") : NULL;
        int exit_code = (ev && ev->type == JSON_NUMBER) ? (int)ev->num_val : 0;
        verify_match_t *m = verify_find_canonical_match(command, canonicals, nc, exit_code, 1);
        char pack[16384];
        pack[0] = '\0';
        if (!m) {
            snprintf(pack, sizeof(pack), "None");
        } else {
            size_t off = 0;
            char tmp[64];
            apnd(pack, sizeof(pack), &off, "(");
            apnd_py_repr(pack, sizeof(pack), &off, m->canonical ? m->canonical : "");
            apnd(pack, sizeof(pack), &off, ", [");
            for (int t = 0; t < m->trailing_n; t++) {
                if (t) apnd(pack, sizeof(pack), &off, ", ");
                apnd_py_repr(pack, sizeof(pack), &off, m->trailing[t] ? m->trailing[t] : "");
                free(m->trailing[t]);
            }
            free(m->trailing);
            apnd(pack, sizeof(pack), &off, "], ");
            if (m->has_status) {
                snprintf(tmp, sizeof(tmp), "%d", m->status);
                apnd(pack, sizeof(pack), &off, tmp);
            } else {
                apnd(pack, sizeof(pack), &off, "None");
            }
            apnd(pack, sizeof(pack), &off, ")");
            free(m->canonical);
            free(m);
        }
        WCUP_VALSTR(pack);
        if (canonicals) {
            for (int t = 0; t < nc; t++) free(canonicals[t]);
            free(canonicals);
        }
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_find_canonical_match");
    }
    return 0;
}
