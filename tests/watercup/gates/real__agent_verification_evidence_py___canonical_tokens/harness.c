/* gate: _canonical_tokens
 * Wired harness: calls verify_canonical_tokens
 * (verification_evidence.c) with the fixture canonical string
 * (canonical_hex for byte-exact commands). The previous harness
 * echoed the fixture expected field. Renders str(list) with
 * Python repr() quoting. Missing/non-string canonical renders
 * [], mirroring shlex.split(None) reading the (EOF) stdin of
 * both gate runners.
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
extern char **verify_canonical_tokens(const char *canonical, int *out_count);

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

static int ct_has_key(const json_t *fx, const char *key) {
    if (!fx || fx->type != JSON_OBJECT) return 0;
    for (size_t k = 0; k < fx->c.count; k++)
        if (strcmp(fx->c.keys[k], key) == 0) return 1;
    return 0;
}

static int ct_hexval(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return 0;
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_canonical_tokens");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char cmd_buf[4096];
        const char *cmd = NULL;
        int cmd_ok = 0;
        if (ct_has_key(fx, "canonical_hex")) {
            const json_t *hv = json_obj_get(fx, "canonical_hex");
            if (hv && hv->type == JSON_STRING && hv->str_val) {
                size_t o = 0;
                for (const char *h = hv->str_val; h[0] && h[1] && o < sizeof(cmd_buf) - 1; h += 2)
                    cmd_buf[o++] = (char)(ct_hexval(h[0]) * 16 + ct_hexval(h[1]));
                cmd_buf[o] = '\0';
                cmd = cmd_buf;
                cmd_ok = 1;
            }
        } else {
            const json_t *cv = fx ? json_obj_get(fx, "canonical") : NULL;
            if (cv && cv->type == JSON_STRING) {
                snprintf(cmd_buf, sizeof(cmd_buf), "%s", cv->str_val ? cv->str_val : "");
                cmd = cmd_buf;
                cmd_ok = 1;
            }
        }
        char pack[16384];
        pack[0] = '\0';
        if (!cmd_ok) {
            snprintf(pack, sizeof(pack), "[]");
        } else {
            int n = 0;
            char **toks = verify_canonical_tokens(cmd, &n);
            size_t off = 0;
            apnd(pack, sizeof(pack), &off, "[");
            for (int t = 0; t < n; t++) {
                if (t) apnd(pack, sizeof(pack), &off, ", ");
                apnd_py_repr(pack, sizeof(pack), &off, toks[t] ? toks[t] : "");
                free(toks[t]);
            }
            free(toks);
            apnd(pack, sizeof(pack), &off, "]");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_canonical_tokens");
    }
    return 0;
}
