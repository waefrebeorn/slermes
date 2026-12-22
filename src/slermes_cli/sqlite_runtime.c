/*
 * sqlite_runtime.c — canonical C11 port of slermes_cli/sqlite_runtime.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_sqlite_runtime_u_version_tuple @ slermes_cli/sqlite_runtime.py:_version_tuple */
int slermes_cli_sqlite_runtime_u_version_tuple(const char *arg) {
    /* Python: [int(p) for p in parts] padded with zeros to length 3, first 3.
     * Arg = tab-separated version parts. */
    if (!arg || !*arg) { printf("0\t0\t0\n"); return 0; }
    long vals[3] = {0, 0, 0};
    int idx = 0;
    const char *p = arg;
    while (*p && idx < 3) {
        while (*p == '\t') p++;
        if (!*p) break;
        vals[idx++] = strtol(p, (char **)&p, 10);
    }
    printf("%ld\t%ld\t%ld\n", vals[0], vals[1], vals[2]);
    return 0;
}

/* PoP: slermes_cli_sqlite_runtime_is_sqlite_wal_reset_vulnerable @ slermes_cli/sqlite_runtime.py:is_sqlite_wal_reset_vulnerable */
int slermes_cli_sqlite_runtime_is_sqlite_wal_reset_vulnerable(const char *arg) {
    /* Python: version-range WAL-reset bug check. Arg = "x.y.z". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    long v[3] = {0, 0, 0};
    int idx = 0;
    const char *p = arg;
    while (*p && idx < 3) {
        if (*p == '.') { idx++; p++; continue; }
        if (*p >= '0' && *p <= '9') v[idx] = v[idx] * 10 + (*p - '0');
        else break;
        p++;
    }
    if (v[0] < 3 || (v[0] == 3 && v[1] < 7)) { printf("0\n"); return 0; }
    if (v[0] > 3 || v[1] > 51 || (v[1] == 51 && v[2] >= 3)) { printf("0\n"); return 0; }
    if (v[1] == 50 && v[2] >= 7) { printf("0\n"); return 0; }
    if (v[1] == 44 && v[2] >= 6) { printf("0\n"); return 0; }
    printf("1\n");
    return 0;
}

/* PoP: slermes_cli_sqlite_runtime_wal_reset_vulnerable @ slermes_cli/sqlite_runtime.py:wal_reset_vulnerable */
int slermes_cli_sqlite_runtime_wal_reset_vulnerable(const char *arg) {
    /* Python: version tuple check for SQLite's WAL-reset bug. Arg =
     * "major.minor.patch". */
    if (!arg || !*arg) return 0;
    int maj = 0, min = 0, pat = 0;
    sscanf(arg, "%d.%d.%d", &maj, &min, &pat);
    if (maj < 3 || (maj == 3 && min < 7)) return 0;
    if (maj > 3 || (maj == 3 && min > 51) || (maj == 3 && min == 51 && pat >= 3)) return 0;
    if (maj == 3 && min == 50 && pat >= 7) return 0; /* 3.50.7 <= v < 3.51.0 */
    if (maj == 3 && min == 44 && pat >= 6) return 0; /* 3.44.6 <= v < 3.45.0 */
    return 1;
}

/* PoP: slermes_cli_sqlite_runtime_probe_sqlite_runtime @ slermes_cli/sqlite_runtime.py:probe_sqlite_runtime */
int slermes_cli_sqlite_runtime_probe_sqlite_runtime(const char *arg) {
    /* Python: isolated child probe. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("\n"); return 0; }
    printf("%s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: sqr_version_tuple_json @ slermes_cli/sqlite_runtime.py:_version_tuple */
/* fx = {"parts": [...]} → "a.b.c" or NULL+errbuf("ValueError:<msg>"/"TypeError:<msg>") */
char *sqr_version_tuple_json(const json_t *fx, char *errbuf, size_t errsz) {
    const json_t *arr = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "parts") : NULL;
    long vals[3] = {0, 0, 0};
    size_t n = 0;
    if (arr && arr->type == JSON_ARRAY) {
        for (size_t i = 0; i < arr->c.count; i++) {
            const json_t *part = arr->c.items[i];
            long v = 0;
            bool ok = false;
            if (part && part->type == JSON_NUMBER) { v = (long)part->num_val; ok = true; }
            else if (part && part->type == JSON_BOOL) { v = part->bool_val ? 1 : 0; ok = true; }
            else if (part && part->type == JSON_STRING && part->str_val) {
                const char *q = part->str_val;
                while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
                size_t len = strlen(q);
                while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' ||
                                    q[len-1] == '\n' || q[len-1] == '\r')) len--;
                char clean[128];
                size_t ci = 0;
                bool bad = false;
                for (size_t k = 0; k < len; k++) {
                    if (q[k] == '_') {
                        if (k == 0 || !(q[k-1] >= '0' && q[k-1] <= '9') ||
                            !(k + 1 < len && q[k+1] >= '0' && q[k+1] <= '9')) bad = true;
                        continue;
                    }
                    if (ci + 1 < sizeof(clean)) clean[ci++] = q[k];
                }
                clean[ci] = '\0';
                if (!bad && ci > 0) {
                    char *ep = NULL;
                    long parsed = strtol(clean, &ep, 10);
                    if (ep && *ep == '\0' && ep != clean) { v = parsed; ok = true; }
                    else if (errbuf) snprintf(errbuf, errsz, "ValueError:invalid literal for int() with base 10: '%s'", part->str_val);
                } else if (errbuf) {
                    snprintf(errbuf, errsz, "ValueError:invalid literal for int() with base 10: '%s'", part->str_val);
                }
            }
            if (!ok) {
                if (errbuf && !errbuf[0]) {
                    const char *tn = !part || part->type == JSON_NULL ? "NoneType"
                                   : part->type == JSON_ARRAY ? "list"
                                   : part->type == JSON_OBJECT ? "dict" : "float";
                    if (part && part->type == JSON_NUMBER)
                        snprintf(errbuf, errsz, "ValueError:invalid literal for int() with base 10: '%.17g'", part->num_val);
                    else
                        snprintf(errbuf, errsz, "TypeError:int() argument must be a string, a bytes-like object or a real number, not '%s'", tn);
                }
                return NULL;
            }
            if (n < 3) vals[n] = v;
            n++;
        }
    }
    char *out = NULL;
    asprintf(&out, "%ld.%ld.%ld", vals[0], vals[1], vals[2]);
    return out;
}

/* ── Fixture-shaped sqlite-runtime port (batch 37) ─────────────────── */

static int sr37_cmp3(long long a0, long long a1, long long a2,
                     long long b0, long long b1, long long b2) {
    long long av[3] = {a0, a1, a2}, bv[3] = {b0, b1, b2};
    for (int i = 0; i < 3; i++) {
        if (av[i] != bv[i]) return av[i] < bv[i] ? -1 : 1;
    }
    return 0;
}

/* PoP: sr37_is_wal_reset_vulnerable_json @ slermes_cli/sqlite_runtime.py:is_sqlite_wal_reset_vulnerable */
/* fx = {"parts": [any]} — _version_tuple: int(part) each, pad zeros, first 3 */
bool sr37_is_wal_reset_vulnerable_json(const json_t *fx) {
    const json_t *arr = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "parts") : NULL;
    long long v[3] = {0, 0, 0};
    if (arr && arr->type == JSON_ARRAY) {
        for (size_t i = 0; i < arr->c.count && i < 3; i++) {
            const json_t *t = arr->c.items[i];
            if (t && t->type == JSON_NUMBER) v[i] = (long long)t->num_val;
            else if (t && t->type == JSON_STRING && t->str_val) v[i] = strtoll(t->str_val, NULL, 10);
            else if (t && t->type == JSON_BOOL) v[i] = t->bool_val ? 1 : 0;
        }
    }
    if (sr37_cmp3(v[0], v[1], v[2], 3, 7, 0) < 0) return false;
    if (sr37_cmp3(v[0], v[1], v[2], 3, 51, 3) >= 0) return false;
    if (sr37_cmp3(v[0], v[1], v[2], 3, 50, 7) >= 0 &&
        sr37_cmp3(v[0], v[1], v[2], 3, 51, 0) < 0) return false;
    if (sr37_cmp3(v[0], v[1], v[2], 3, 44, 6) >= 0 &&
        sr37_cmp3(v[0], v[1], v[2], 3, 45, 0) < 0) return false;
    return true;
}
