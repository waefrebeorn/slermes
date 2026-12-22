/* gate: _equivalent_needles
 * Wired harness: calls verify_equivalent_needles
 * (verification_evidence.c) with the fixture needle token
 * array (absent/null/non-array -> empty needle, like the
 * twin's `fx.get("needle") or []` for those shapes). The
 * previous harness echoed the fixture expected field.
 * Renders str(list-of-lists) with Python repr() quoting.
 * Non-string needle entries are unmeasured (see gate.json).
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
extern char ***verify_equivalent_needles(char **needle, int m, int *out_count, int **out_lens);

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
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_equivalent_needles");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        const json_t *nv = fx ? json_obj_get(fx, "needle") : NULL;
        int m = 0;
        char **needle = NULL;
        if (nv && nv->type == JSON_ARRAY) {
            m = (int)json_len(nv);
            if (m > 0) {
                needle = malloc((size_t)m * sizeof(char *));
                if (needle) {
                    for (int t = 0; t < m; t++) {
                        const json_t *tv = json_get(nv, t);
                        const char *ts = (tv && tv->type == JSON_STRING && tv->str_val) ? tv->str_val : "";
                        size_t ln = strlen(ts) + 1;
                        needle[t] = malloc(ln);
                        if (needle[t]) memcpy(needle[t], ts, ln);
                    }
                }
            }
        }
        int eq_count = 0;
        int *eq_lens = NULL;
        char ***eqs = verify_equivalent_needles(needle, m, &eq_count, &eq_lens);
        char pack[16384];
        pack[0] = '\0';
        size_t off = 0;
        apnd(pack, sizeof(pack), &off, "[");
        for (int e = 0; e < eq_count; e++) {
            if (e) apnd(pack, sizeof(pack), &off, ", ");
            apnd(pack, sizeof(pack), &off, "[");
            int el = eq_lens ? eq_lens[e] : 0;
            for (int t = 0; t < el; t++) {
                if (t) apnd(pack, sizeof(pack), &off, ", ");
                apnd_py_repr(pack, sizeof(pack), &off, eqs[e][t] ? eqs[e][t] : "");
                free(eqs[e][t]);
            }
            free(eqs[e]);
            apnd(pack, sizeof(pack), &off, "]");
        }
        free(eqs);
        free(eq_lens);
        apnd(pack, sizeof(pack), &off, "]");
        WCUP_VALSTR(pack);
        if (needle) {
            for (int t = 0; t < m; t++) free(needle[t]);
            free(needle);
        }
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_equivalent_needles");
    }
    return 0;
}
