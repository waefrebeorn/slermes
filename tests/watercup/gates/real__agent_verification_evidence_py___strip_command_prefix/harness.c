/* gate: _strip_command_prefix
 * Wired harness: calls verify_strip_command_prefix
 * (verification_evidence.c) with the fixture token array
 * (absent/null/non-array -> empty, like the twin's `or []`).
 * The previous harness echoed the fixture expected field.
 * Renders str(remaining tokens) with Python repr() quoting.
 * Non-string token entries are unmeasured.
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
extern char **verify_strip_command_prefix(char **tokens, int n, int *out_n);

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
        WCUP_BEGIN("_strip_command_prefix");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        const json_t *tv = fx ? json_obj_get(fx, "tokens") : NULL;
        int n = 0;
        char **tokens = NULL;
        if (tv && tv->type == JSON_ARRAY) {
            n = (int)json_len(tv);
            if (n > 0) {
                tokens = malloc((size_t)n * sizeof(char *));
                if (tokens) {
                    for (int t = 0; t < n; t++) {
                        const json_t *e = json_get(tv, t);
                        const char *ts = (e && e->type == JSON_STRING && e->str_val) ? e->str_val : "";
                        size_t ln = strlen(ts) + 1;
                        tokens[t] = malloc(ln);
                        if (tokens[t]) memcpy(tokens[t], ts, ln);
                    }
                }
            }
        }
        int out_n = 0;
        char **rest = verify_strip_command_prefix(tokens, n, &out_n);
        char pack[16384];
        pack[0] = '\0';
        size_t off = 0;
        apnd(pack, sizeof(pack), &off, "[");
        for (int t = 0; t < out_n; t++) {
            if (t) apnd(pack, sizeof(pack), &off, ", ");
            apnd_py_repr(pack, sizeof(pack), &off, rest[t] ? rest[t] : "");
        }
        apnd(pack, sizeof(pack), &off, "]");
        WCUP_VALSTR(pack);
        if (tokens) {
            for (int t = 0; t < n; t++) free(tokens[t]);
            free(tokens);
        }
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_strip_command_prefix");
    }
    return 0;
}
