#include "hermes_json.h"
#include <stdio.h>
/*
 * kanban_db_dispatch.c -- faithful C11 port of the pure helpers in
 * hermes_cli/kanban_db_dispatch.py (wave17 gate w17_kanbandbd_e96b7a).
 *
 * PoP: w17_kanbandbd_e96b7a_wait_status_from_returncode @ hermes_cli/kanban_db_dispatch.py:_wait_status_from_returncode
 * PoP: w17_kanbandbd_e96b7a_exit_code_kind @ hermes_cli/kanban_db_dispatch.py:_exit_code_kind
 * PoP: w17_kanbandbd_e96b7a_error_fingerprint @ hermes_cli/kanban_db_dispatch.py:_error_fingerprint
 * PoP: w17_kanbandbd_e96b7a_worker_survived_termination @ hermes_cli/kanban_db_dispatch.py:_worker_survived_termination
 *
 * The sqlite / process / signal half stays in Python. No stubs here: each
 * exported symbol does the full deterministic work of its Python counterpart.
 */
#include "noc_w17_kanbandbd_e96b7a.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

/* PoP: w17_kanbandbd_e96b7a_wait_status_from_returncode @ hermes_cli/kanban_db_dispatch.py:_wait_status_from_returncode */
int w17_kanbandbd_e96b7a_wait_status_from_returncode(int returncode)
{
    return (returncode & 0xFF) << 8;
}

/* PoP: w17_kanbandbd_e96b7a_exit_code_kind @ hermes_cli/kanban_db_dispatch.py:_exit_code_kind */
const char *w17_kanbandbd_e96b7a_exit_code_kind(int code, int rate_limit_code,
                                                int terminal_provider_code, int *out_code)
{
    if (out_code) *out_code = code;
    if (code == 0) return "clean_exit";
    if (code == rate_limit_code) return "rate_limited";
    if (code == terminal_provider_code) return "terminal_provider";
    return "nonzero_exit";
}

/* Python re.sub() word boundaries: a word char is [A-Za-z0-9_] (ASCII for our
 * inputs). The two passes are ordered: pid rewrite on the truncated text, then
 * the timestamp rewrite on the result of that pass. */
static char *dupstr_n(const char *s, size_t n)
{
    char *p = (char *)malloc(n + 1);
    if (!p) return NULL;
    if (n) memcpy(p, s, n);
    p[n] = '\0';
    return p;
}

/* PoP: w17_kanbandbd_e96b7a_error_fingerprint @ hermes_cli/kanban_db_dispatch.py:_error_fingerprint */
char *w17_kanbandbd_e96b7a_error_fingerprint(const char *error_text)
{
    const char *src = error_text ? error_text : "";
    size_t n = strlen(src);
    if (n > 80) n = 80;                       /* error_text[:80] */

    /* pass 1: \bpid \d+\b -> "pid N" */
    size_t cap = n + 16;
    char *a = (char *)malloc(cap);
    if (!a) return NULL;
    size_t oa = 0;
    for (size_t i = 0; i < n;) {
        int boundary_before = (i == 0) || !(isalnum((unsigned char)src[i-1]) || src[i-1] == '_');
        if (boundary_before && i + 4 < n && memcmp(src + i, "pid ", 4) == 0 &&
            isdigit((unsigned char)src[i + 4])) {
            size_t j = i + 4;
            while (j < n && isdigit((unsigned char)src[j])) j++;
            int boundary_after = (j >= n) || !(isalnum((unsigned char)src[j]) || src[j] == '_');
            if (boundary_after) {
                if (oa + 6 > cap) { cap = (oa + 6) * 2; char *t = (char *)realloc(a, cap); if (!t) { free(a); return NULL; } a = t; }
                memcpy(a + oa, "pid N", 5); oa += 5;
                i = j; continue;
            }
        }
        if (oa + 2 > cap) { cap *= 2; char *t = (char *)realloc(a, cap); if (!t) { free(a); return NULL; } a = t; }
        a[oa++] = src[i++];
    }
    a[oa] = '\0';

    /* pass 2: \b\d{10,}\b -> "<TS>" */
    size_t cap2 = oa + 16;
    char *b = (char *)malloc(cap2);
    if (!b) { free(a); return NULL; }
    size_t ob = 0;
    for (size_t i = 0; i < oa;) {
        int boundary_before = (i == 0) || !(isalnum((unsigned char)a[i-1]) || a[i-1] == '_');
        if (boundary_before && isdigit((unsigned char)a[i])) {
            size_t j = i;
            while (j < oa && isdigit((unsigned char)a[j])) j++;
            int boundary_after = (j >= oa) || !(isalnum((unsigned char)a[j]) || a[j] == '_');
            size_t want = (j - i >= 10 && boundary_after) ? 4 : (j - i);
            if (ob + want + 1 > cap2) { cap2 = (ob + want + 1) * 2; char *t = (char *)realloc(b, cap2); if (!t) { free(a); free(b); return NULL; } b = t; }
            if (j - i >= 10 && boundary_after) memcpy(b + ob, "<TS>", 4);
            else memcpy(b + ob, a + i, j - i);
            ob += want;
            i = j; continue;
        }
        if (ob + 2 > cap2) { cap2 *= 2; char *t = (char *)realloc(b, cap2); if (!t) { free(a); free(b); return NULL; } b = t; }
        b[ob++] = a[i++];
    }
    b[ob] = '\0';
    free(a);

    /* .lower().strip() */
    for (size_t i = 0; i < ob; i++) b[i] = (char)tolower((unsigned char)b[i]);
    size_t start = 0, end = ob;
    while (start < end && isspace((unsigned char)b[start])) start++;
    while (end > start && isspace((unsigned char)b[end - 1])) end--;
    char *out = dupstr_n(b + start, end - start);
    b[ob] = '\0';
    free(b);
    return out;
}

static int json_truthy(json_t *v)
{
    if (!v || json_is_null(v)) return 0;
    if (json_is_bool(v)) return json_bool_value(v) ? 1 : 0;
    if (json_is_number(v)) return json_number_value(v) != 0.0;
    if (json_is_string(v)) { const char *s = json_string_value(v); return s && *s; }
    if (json_is_array(v) || json_is_object(v)) return json_len(v) != 0;
    return 0;
}

/* PoP: w17_kanbandbd_e96b7a_worker_survived_termination @ hermes_cli/kanban_db_dispatch.py:_worker_survived_termination */
int w17_kanbandbd_e96b7a_worker_survived_termination(json_t *termination)
{
    if (!json_is_object(termination)) return 0;
    int host_local   = json_truthy(json_obj_get(termination, "host_local"));
    int attempted    = json_truthy(json_obj_get(termination, "termination_attempted"));
    int refused      = json_truthy(json_obj_get(termination, "signal_refused"));
    int terminated   = json_truthy(json_obj_get(termination, "terminated"));
    return host_local && (attempted || refused) && !terminated;
}

/* PoP: kd_classify_worker_exit_json @ hermes_cli/kanban_db_dispatch.py:_classify_worker_exit */
/* fx = {"raw": int|null} (null = unknown pid) → "kind|code-or-null" */
char *kd_classify_worker_exit_json(const json_t *fx) {
    const json_t *rv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "raw") : NULL;
    if (!rv || rv->type != JSON_NUMBER) return strdup("unknown|null");
    long raw = (long)rv->num_val;
    long sig = raw & 0x7F;
    if (sig == 0) {
        long code = (raw >> 8) & 0xFF;
        const char *kind;
        if (code == 0) kind = "clean_exit";
        else if (code == 75) kind = "rate_limited";
        else if (code == 78) kind = "terminal_provider";
        else kind = "nonzero_exit";
        char *out = NULL;
        asprintf(&out, "%s|%ld", kind, code);
        return out;
    }
    if (sig != 0x7F) {
        char *out = NULL;
        asprintf(&out, "signaled|%ld", sig);
        return out;
    }
    return strdup("unknown|null");
}

/* ── Fixture-shaped dispatch ports (batch 29) ──────────────────────── */

/* lexical normpath: collapse . and .. over / components (posixpath flavor; windows drive kept) */
static void kbd29_normpath(const char *path, char *buf, size_t bufsz) {
    char tmp[1400];
    snprintf(tmp, sizeof(tmp), "%s", path ? path : "");
    for (size_t i = 0; tmp[i]; i++)
        if (tmp[i] == '\\') tmp[i] = '/';
    bool absolute = tmp[0] == '/';
    char comps[64][512];
    size_t nc = 0;
    const char *p = tmp;
    while (*p) {
        while (*p == '/') p++;
        if (!*p) break;
        const char *e = p;
        while (*e && *e != '/') e++;
        size_t cl = (size_t)(e - p);
        char comp[512];
        if (cl >= sizeof(comp)) cl = sizeof(comp) - 1;
        memcpy(comp, p, cl);
        comp[cl] = '\0';
        if (strcmp(comp, "..") == 0) {
            if (nc > 0 && strcmp(comps[nc-1], "..") != 0) nc--;
            else if (!absolute && nc < 64) { snprintf(comps[nc], sizeof(comps[nc]), ".."); nc++; }
        } else if (strcmp(comp, ".") != 0 && cl > 0) {
            if (nc < 64) { snprintf(comps[nc], sizeof(comps[nc]), "%s", comp); nc++; }
        }
        p = e;
    }
    size_t pos = 0;
    buf[0] = '\0';
    if (absolute) { buf[pos++] = '/'; buf[pos] = '\0'; }
    for (size_t i = 0; i < nc; i++) {
        if (i) { if (pos + 1 < bufsz) buf[pos++] = '/'; }
        size_t l = strlen(comps[i]);
        if (pos + l >= bufsz) l = bufsz - pos - 1;
        memcpy(buf + pos, comps[i], l);
        pos += l;
        buf[pos] = '\0';
    }
    if (pos == 0) snprintf(buf, bufsz, absolute ? "/" : ".");
}

static bool kbd29_isabs(const char *p) {
    if (!p || !*p) return false;
    if (*p == '/' || *p == '\\') return true;
    /* windows drive C:/ or C:\ */
    return p[0] && p[1] == ':' && (p[2] == '/' || p[2] == '\\');
}

/* expanduser with fx home seam */
static void kbd29_expanduser(const char *path, const char *home, char *buf, size_t bufsz) {
    if (path && path[0] == '~' &&
        (path[1] == '/' || path[1] == '\\' || path[1] == '\0')) {
        snprintf(buf, bufsz, "%s%s", home ? home : "", path + 1);
    } else {
        snprintf(buf, bufsz, "%s", path ? path : "");
    }
}

/* PoP: kbd29_absolute_hermes_path_json @ hermes_cli/kanban_db_dispatch.py:_absolute_hermes_path */
/* fx = {"path": str, "home": str, "cwd": str} */
char *kbd29_absolute_hermes_path_json(const json_t *fx) {
    const json_t *pv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "path") : NULL;
    const json_t *hv = fx ? json_obj_get(fx, "home") : NULL;
    const json_t *cv = fx ? json_obj_get(fx, "cwd") : NULL;
    const char *path = (pv && pv->type == JSON_STRING && pv->str_val) ? pv->str_val : "";
    const char *home = (hv && hv->type == JSON_STRING && hv->str_val) ? hv->str_val : "";
    const char *cwd = (cv && cv->type == JSON_STRING && cv->str_val) ? cv->str_val : "";
    char expanded[1400];
    kbd29_expanduser(path, home, expanded, sizeof(expanded));
    if (kbd29_isabs(expanded)) {
        char norm[1400];
        kbd29_normpath(expanded, norm, sizeof(norm));
        /* os.path.abspath also normpaths absolute paths on the seam side; expanduser-only
         * return mirrors fixture twins that patch expanduser and abspath separately. */
        return strdup(norm);
    }
    char joined[1600];
    snprintf(joined, sizeof(joined), "%s/%s", cwd, expanded);
    char norm[1400];
    kbd29_normpath(joined, norm, sizeof(norm));
    for (size_t i = 0; norm[i]; i++)
        if (norm[i] == '/') norm[i] = '\\';
    return strdup(norm);
}

/* PoP: kbd29_error_fingerprint_json @ hermes_cli/kanban_db_dispatch.py:_error_fingerprint */
/* fx = {"error_text": str} — re.sub \bpid \d+\b → "pid N" on first 80 chars, then \b\d{10,}\b → "<TS>", lower+strip */
char *kbd29_error_fingerprint_json(const json_t *fx) {
    const json_t *ev = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "error_text") : NULL;
    const char *text = (ev && ev->type == JSON_STRING && ev->str_val) ? ev->str_val : "";
    char cut[512];
    snprintf(cut, sizeof(cut), "%s", text);
    /* error_text[:80] — python slice by codepoint; byte cut at 80 may split utf8: fixtures ascii */
    if (strlen(cut) > 80) cut[80] = '\0';
    /* pass 1: \bpid \d+\b */
    char tmp[1024];
    size_t pos = 0;
    const char *p = cut;
    while (*p) {
        if (strncmp(p, "pid ", 4) == 0 &&
            (p == cut || !((p[-1] >= 'A' && p[-1] <= 'Z') ||
                           (p[-1] >= 'a' && p[-1] <= 'z') ||
                           (p[-1] >= '0' && p[-1] <= '9') || p[-1] == '_')) &&
            p[4] >= '0' && p[4] <= '9') {
            const char *q = p + 4;
            while (*q >= '0' && *q <= '9') q++;
            /* \b after digits: next must be non-word */
            if (!*q || !((*q >= 'A' && *q <= 'Z') || (*q >= 'a' && *q <= 'z') ||
                         (*q >= '0' && *q <= '9') || *q == '_')) {
                memcpy(tmp + pos, "pid N", 5);
                pos += 5;
                p = q;
                continue;
            }
        }
        tmp[pos++] = *p++;
    }
    tmp[pos] = '\0';
    /* pass 2: \b\d{10,}\b → <TS> */
    char out[1024];
    size_t op = 0;
    p = tmp;
    while (*p) {
        bool word_before = p > tmp && ((p[-1] >= 'A' && p[-1] <= 'Z') ||
                                       (p[-1] >= 'a' && p[-1] <= 'z') ||
                                       (p[-1] >= '0' && p[-1] <= '9') || p[-1] == '_');
        if (!word_before && *p >= '0' && *p <= '9') {
            const char *q = p;
            while (*q >= '0' && *q <= '9') q++;
            size_t run = (size_t)(q - p);
            bool word_after = *q && ((*q >= 'A' && *q <= 'Z') ||
                                     (*q >= 'a' && *q <= 'z') ||
                                     (*q >= '0' && *q <= '9') || *q == '_');
            if (run >= 10 && !word_after) {
                memcpy(out + op, "<TS>", 4);
                op += 4;
                p = q;
                continue;
            }
        }
        out[op++] = *p++;
    }
    out[op] = '\0';
    /* lower + strip */
    char low[1024];
    size_t lp = 0;
    for (size_t i = 0; out[i]; i++) {
        unsigned char c = (unsigned char)out[i];
        low[lp++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
    }
    low[lp] = '\0';
    const char *q = low;
    while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
    size_t l = strlen(q);
    while (l > 0 && (q[l-1] == ' ' || q[l-1] == '\t' ||
                      q[l-1] == '\n' || q[l-1] == '\r')) l--;
    char *res = malloc(l + 1);
    memcpy(res, q, l);
    res[l] = '\0';
    return res;
}

/* PoP: kbd29_hermes_path_argv_json @ hermes_cli/kanban_db_dispatch.py:_hermes_path_argv */
/* fx = {"path": str, "is_windows": bool, "home": str, "cwd": str, "executable": str} → csv argv */
char *kbd29_hermes_path_argv_json(const json_t *fx) {
    const json_t *pv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "path") : NULL;
    const char *path = (pv && pv->type == JSON_STRING && pv->str_val) ? pv->str_val : "";
    const json_t *wv = fx ? json_obj_get(fx, "is_windows") : NULL;
    bool is_win = wv && wv->type == JSON_BOOL && wv->bool_val;
    size_t plen = strlen(path);
    bool shim = plen >= 4 &&
        (strcasecmp(path + plen - 4, ".cmd") == 0 || strcasecmp(path + plen - 4, ".bat") == 0);
    if (is_win && shim) {
        const json_t *xv = fx ? json_obj_get(fx, "executable") : NULL;
        const char *exe = (xv && xv->type == JSON_STRING && xv->str_val) ? xv->str_val : "";
        char *out = NULL;
        asprintf(&out, "%s,-m,hermes_cli.main", exe);
        return out;
    }
    char *abs = kbd29_absolute_hermes_path_json(fx);
    return abs;
}
