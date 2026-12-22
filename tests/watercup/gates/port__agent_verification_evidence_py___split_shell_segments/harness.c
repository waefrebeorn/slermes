/* gate: _split_shell_segments
 * Wired harness: calls ve_split_shell_segments
 * (verif_evidence_flow2.c public wrapper over the seam port
 * with a real shlex.split seam). The previous harness echoed
 * the fixture expected field. Renders str(segments) like the
 * twin: [_ShellSegment(tokens=[...], following_operator=...)]
 * with Python repr() string quoting. A missing/non-string
 * command renders exc:TypeError, mirroring len(None).
 * command_hex carries byte-exact commands (see twin).
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"
extern json_t *ve_split_shell_segments(const char *command, bool posix);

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

static bool fx_has_key(const json_t *fx, const char *key) {
    if (!fx || fx->type != JSON_OBJECT) return false;
    for (size_t k = 0; k < fx->c.count; k++)
        if (strcmp(fx->c.keys[k], key) == 0) return true;
    return false;
}

static int hexval(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return 0;
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_split_shell_segments");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char cmd_buf[4096];
        const char *cmd = NULL;
        bool cmd_ok = false;
        if (fx_has_key(fx, "command_hex")) {
            const json_t *hv = json_obj_get(fx, "command_hex");
            if (hv && hv->type == JSON_STRING && hv->str_val) {
                size_t o = 0;
                for (const char *h = hv->str_val; h[0] && h[1] && o < sizeof(cmd_buf) - 1; h += 2)
                    cmd_buf[o++] = (char)(hexval(h[0]) * 16 + hexval(h[1]));
                cmd_buf[o] = '\0';
                cmd = cmd_buf;
                cmd_ok = true;
            }
        } else {
            const json_t *cv = fx ? json_obj_get(fx, "command") : NULL;
            if (cv && cv->type == JSON_STRING) {
                snprintf(cmd_buf, sizeof(cmd_buf), "%s", cv->str_val ? cv->str_val : "");
                cmd = cmd_buf;
                cmd_ok = true;
            }
        }
        bool posix = true;
        if (fx_has_key(fx, "posix")) {
            const json_t *pv = json_obj_get(fx, "posix");
            posix = false;
            if (pv) {
                if (pv->type == JSON_BOOL) posix = pv->bool_val;
                else if (pv->type == JSON_NUMBER) posix = pv->num_val != 0.0;
                else if (pv->type == JSON_STRING) posix = pv->str_val && pv->str_val[0] != '\0';
                else if (pv->type == JSON_ARRAY || pv->type == JSON_OBJECT) posix = pv->c.count > 0;
            }
        }
        char pack[16384];
        pack[0] = '\0';
        if (!cmd_ok) {
            snprintf(pack, sizeof(pack), "exc:TypeError");
        } else {
            json_t *segs = ve_split_shell_segments(cmd, posix);
            size_t off = 0;
            apnd(pack, sizeof(pack), &off, "[");
            if (segs && segs->type == JSON_ARRAY) {
                for (size_t k = 0; k < json_len(segs); k++) {
                    const json_t *e = json_get(segs, k);
                    if (k) apnd(pack, sizeof(pack), &off, ", ");
                    apnd(pack, sizeof(pack), &off, "_ShellSegment(tokens=[");
                    const json_t *toks = e ? json_obj_get(e, "tokens") : NULL;
                    if (toks && toks->type == JSON_ARRAY) {
                        for (size_t t = 0; t < json_len(toks); t++) {
                            const json_t *tv = json_get(toks, t);
                            if (t) apnd(pack, sizeof(pack), &off, ", ");
                            apnd_py_repr(pack, sizeof(pack), &off,
                                         (tv && tv->type == JSON_STRING && tv->str_val) ? tv->str_val : "");
                        }
                    }
                    apnd(pack, sizeof(pack), &off, "], following_operator=");
                    const json_t *op = e ? json_obj_get(e, "following_operator") : NULL;
                    if (!op || op->type == JSON_NULL)
                        apnd(pack, sizeof(pack), &off, "None");
                    else
                        apnd_py_repr(pack, sizeof(pack), &off,
                                     (op->type == JSON_STRING && op->str_val) ? op->str_val : "");
                    apnd(pack, sizeof(pack), &off, ")");
                }
            }
            apnd(pack, sizeof(pack), &off, "]");
            if (segs) json_free(segs);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_split_shell_segments");
    }
    return 0;
}
