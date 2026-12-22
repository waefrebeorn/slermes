/* gate: _ad_hoc_script_args
 * Wired harness: calls verify_ad_hoc_script_args
 * (verification_evidence.c) with fixture tokens; "$SCRIPT"
 * entries materialize under the same tempdir env chain the
 * twin's tempfile.gettempdir() uses. The previous harness
 * echoed the fixture expected field. Renders None or the
 * trailing-args list with Python repr() quoting.
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
extern char **verify_ad_hoc_script_args(char **tokens, int n, const char *root, int *out_n);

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
        WCUP_BEGIN("_ad_hoc_script_args");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        const char *tmpdir = getenv("TMPDIR");
        if (!tmpdir || !*tmpdir) tmpdir = getenv("TEMP");
        if (!tmpdir || !*tmpdir) tmpdir = getenv("TMP");
        if (!tmpdir || !*tmpdir) tmpdir = "/tmp";
        const json_t *snv = fx ? json_obj_get(fx, "script_name") : NULL;
        const char *sname = (snv && snv->type == JSON_STRING && snv->str_val && snv->str_val[0])
                                ? snv->str_val : "hermes-verify-x.py";
        char script[1024];
        snprintf(script, sizeof(script), "%s/%s", tmpdir, sname);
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
                        tokens[t] = xstrdup2(strcmp(ts, "$SCRIPT") == 0 ? script : ts);
                    }
                }
            }
        }
        const json_t *rv = fx ? json_obj_get(fx, "root") : NULL;
        const char *root = (rv && rv->type == JSON_STRING && rv->str_val && rv->str_val[0])
                               ? rv->str_val : ".";
        int out_n = 0;
        char **trail = verify_ad_hoc_script_args(tokens, n, root, &out_n);
        char pack[16384];
        pack[0] = '\0';
        if (!trail) {
            snprintf(pack, sizeof(pack), "None");
        } else {
            size_t off = 0;
            apnd(pack, sizeof(pack), &off, "[");
            for (int t = 0; t < out_n; t++) {
                if (t) apnd(pack, sizeof(pack), &off, ", ");
                apnd_py_repr(pack, sizeof(pack), &off, trail[t] ? trail[t] : "");
                free(trail[t]);
            }
            free(trail);
            apnd(pack, sizeof(pack), &off, "]");
        }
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
        WCUP_END("_ad_hoc_script_args");
    }
    return 0;
}
