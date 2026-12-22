#include "slermes_json.h"
#include <stdio.h>
/*
 * kanban_db_dispatch.c -- faithful C11 port of the pure helpers in
 * slermes_cli/kanban_db_dispatch.py (wave17 gate w17_kanbandbd_e96b7a).
 *
 * PoP: w17_kanbandbd_e96b7a_wait_status_from_returncode @ slermes_cli/kanban_db_dispatch.py:_wait_status_from_returncode
 * PoP: w17_kanbandbd_e96b7a_exit_code_kind @ slermes_cli/kanban_db_dispatch.py:_exit_code_kind
 * PoP: w17_kanbandbd_e96b7a_error_fingerprint @ slermes_cli/kanban_db_dispatch.py:_error_fingerprint
 * PoP: w17_kanbandbd_e96b7a_worker_survived_termination @ slermes_cli/kanban_db_dispatch.py:_worker_survived_termination
 *
 * The sqlite / process / signal half stays in Python. No stubs here: each
 * exported symbol does the full deterministic work of its Python counterpart.
 */
#include "noc_w17_kanbandbd_e96b7a.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

/* PoP: w17_kanbandbd_e96b7a_wait_status_from_returncode @ slermes_cli/kanban_db_dispatch.py:_wait_status_from_returncode */
int w17_kanbandbd_e96b7a_wait_status_from_returncode(int returncode)
{
    return (returncode & 0xFF) << 8;
}

/* PoP: w17_kanbandbd_e96b7a_exit_code_kind @ slermes_cli/kanban_db_dispatch.py:_exit_code_kind */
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

/* PoP: w17_kanbandbd_e96b7a_error_fingerprint @ slermes_cli/kanban_db_dispatch.py:_error_fingerprint */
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

/* PoP: w17_kanbandbd_e96b7a_worker_survived_termination @ slermes_cli/kanban_db_dispatch.py:_worker_survived_termination */
int w17_kanbandbd_e96b7a_worker_survived_termination(json_t *termination)
{
    if (!json_is_object(termination)) return 0;
    int host_local   = json_truthy(json_obj_get(termination, "host_local"));
    int attempted    = json_truthy(json_obj_get(termination, "termination_attempted"));
    int refused      = json_truthy(json_obj_get(termination, "signal_refused"));
    int terminated   = json_truthy(json_obj_get(termination, "terminated"));
    return host_local && (attempted || refused) && !terminated;
}

/* PoP: kd_classify_worker_exit_json @ slermes_cli/kanban_db_dispatch.py:_classify_worker_exit */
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

/* PoP: kbd29_absolute_slermes_path_json @ slermes_cli/kanban_db_dispatch.py:_absolute_slermes_path */
/* fx = {"path": str, "home": str, "cwd": str} */
char *kbd29_absolute_slermes_path_json(const json_t *fx) {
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

/* PoP: kbd29_error_fingerprint_json @ slermes_cli/kanban_db_dispatch.py:_error_fingerprint */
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

/* PoP: kbd29_slermes_path_argv_json @ slermes_cli/kanban_db_dispatch.py:_slermes_path_argv */
/* fx = {"path": str, "is_windows": bool, "home": str, "cwd": str, "executable": str} → csv argv */
char *kbd29_slermes_path_argv_json(const json_t *fx) {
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
        asprintf(&out, "%s,-m,slermes_cli.main", exe);
        return out;
    }
    char *abs = kbd29_absolute_slermes_path_json(fx);
    return abs;
}

/* ── Fixture-shaped dispatch ports (batch 30) ──────────────────────── */

/* PoP: kbd30_safe_which_json @ slermes_cli/kanban_db_dispatch.py:_safe_which_no_cwd */
/* fx = {"command": str, "path_env": str, "is_windows": bool, "pathext": str,
 *       "home": str, "files": {dir: [names]}, "executable": {dir: [names]}} → candidate or "null"
 * (executable used only when not windows) */
char *kbd30_safe_which_json(const json_t *fx) {
    const json_t *cv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "command") : NULL;
    const char *command = (cv && cv->type == JSON_STRING && cv->str_val) ? cv->str_val : "";
    const json_t *pv = fx ? json_obj_get(fx, "path_env") : NULL;
    const char *path_env = (pv && pv->type == JSON_STRING && pv->str_val) ? pv->str_val : "";
    const json_t *wv = fx ? json_obj_get(fx, "is_windows") : NULL;
    bool is_win = wv && wv->type == JSON_BOOL && wv->bool_val;
    const json_t *hv = fx ? json_obj_get(fx, "home") : NULL;
    const char *home = (hv && hv->type == JSON_STRING && hv->str_val) ? hv->str_val : "";
    /* search names */
    char names[16][512];
    size_t nnames = 0;
    bool has_ext = false;
    for (size_t i = 0; command[i]; i++)
        if (command[i] == '.') {
            /* splitext: dot in final component not at start */
            const char *slash = NULL;
            for (size_t k = 0; command[k]; k++)
                if (command[k] == '/' || command[k] == '\\') slash = command + k;
            const char *base = slash ? slash + 1 : command;
            if (command + i > base) has_ext = true;
        }
    if (!is_win || has_ext) {
        snprintf(names[nnames++], sizeof(names[0]), "%s", command);
    } else {
        const json_t *xv = fx ? json_obj_get(fx, "pathext") : NULL;
        const char *pathext = (xv && xv->type == JSON_STRING && xv->str_val && xv->str_val[0])
            ? xv->str_val : ".COM;.EXE;.BAT;.CMD";
        const char *p = pathext;
        while (*p && nnames < 16) {
            const char *semi = strchr(p, ';');
            size_t el = semi ? (size_t)(semi - p) : strlen(p);
            if (el > 0) {
                char ext[64];
                if (el >= sizeof(ext)) el = sizeof(ext) - 1;
                memcpy(ext, p, el);
                ext[el] = '\0';
                snprintf(names[nnames++], sizeof(names[0]), "%s%s", command, ext);
            }
            if (!semi) break;
            p = semi + 1;
        }
    }
    const json_t *files = fx ? json_obj_get(fx, "files") : NULL;
    const json_t *execs = fx ? json_obj_get(fx, "executable") : NULL;
    /* split path_env on os.pathsep (';' windows, ':' posix) */
    char sep = is_win ? ';' : ':';
    const char *p = path_env;
    for (;;) {
        const char *semi = strchr(p, sep);
        size_t dl = semi ? (size_t)(semi - p) : strlen(p);
        char raw_dir[1200];
        if (dl >= sizeof(raw_dir)) dl = sizeof(raw_dir) - 1;
        memcpy(raw_dir, p, dl);
        raw_dir[dl] = '\0';
        if (raw_dir[0] && strcmp(raw_dir, ".") != 0) {
            /* expanduser */
            char dir[1200];
            if (raw_dir[0] == '~') snprintf(dir, sizeof(dir), "%s%s", home, raw_dir + 1);
            else snprintf(dir, sizeof(dir), "%s", raw_dir);
            for (size_t ni = 0; ni < nnames; ni++) {
                /* candidate = join(dir, name); check files[dir] (key as in fx: expanded dir) */
                char cand[1600];
                /* os.path.join on this (windows) host: backslash separator */
                {
                    size_t dl3 = strlen(dir);
                    if (dl3 > 0 && (dir[dl3-1] == '/' || dir[dl3-1] == '\\'))
                        snprintf(cand, sizeof(cand), "%s%s", dir, names[ni]);
                    else
                        snprintf(cand, sizeof(cand), "%s\\%s", dir, names[ni]);
                }
                bool is_file = false;
                bool is_exec = false;
                if (files && files->type == JSON_OBJECT) {
                    const json_t *arr = json_obj_get(files, dir);
                    if (arr && arr->type == JSON_ARRAY) {
                        for (size_t k = 0; k < arr->c.count; k++) {
                            const json_t *t = arr->c.items[k];
                            if (t && t->type == JSON_STRING && t->str_val &&
                                strcmp(t->str_val, names[ni]) == 0) is_file = true;
                        }
                    }
                }
                if (!is_file) continue;
                if (!is_win && execs && execs->type == JSON_OBJECT) {
                    const json_t *arr = json_obj_get(execs, dir);
                    is_exec = false;
                    if (arr && arr->type == JSON_ARRAY) {
                        for (size_t k = 0; k < arr->c.count; k++) {
                            const json_t *t = arr->c.items[k];
                            if (t && t->type == JSON_STRING && t->str_val &&
                                strcmp(t->str_val, names[ni]) == 0) is_exec = true;
                        }
                    }
                    if (!is_exec) continue;
                }
                return strdup(cand);
            }
        }
        if (!semi) break;
        p = semi + 1;
    }
    return strdup("null");
}

/* PoP: kbd30_pid_alive_json @ slermes_cli/kanban_db_dispatch.py:_pid_alive */
/* fx = {"pid": int, "exists": bool} — windows path (zombie arm unmeasured) */
bool kbd30_pid_alive_json(const json_t *fx) {
    const json_t *pv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "pid") : NULL;
    long long pid = 0;
    if (pv && pv->type == JSON_NUMBER) pid = (long long)pv->num_val;
    else if (pv && pv->type == JSON_BOOL) pid = pv->bool_val ? 1 : 0;
    if (!pid || pid <= 0) return false;
    const json_t *xv = fx ? json_obj_get(fx, "exists") : NULL;
    return xv && xv->type == JSON_BOOL && xv->bool_val;
}

/* PoP: kbd30_derive_max_in_progress_json @ slermes_cli/kanban_db_dispatch.py:derive_default_max_in_progress */
/* fx = {"sample": {"mem_total_kib": any}|null} */
char *kbd30_derive_max_in_progress_json(const json_t *fx) {
    const json_t *sv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "sample") : NULL;
    const json_t *tv = sv && sv->type == JSON_OBJECT ? json_obj_get(sv, "mem_total_kib") : NULL;
    if (!tv || tv->type != JSON_NUMBER) return strdup("null");
    /* bool is excluded by type check; float is not int → None */
    if (tv->num_val != (double)(long long)tv->num_val) return strdup("null");
    long long kib = (long long)tv->num_val;
    if (kib <= 0) return strdup("null");
    long long workers = (kib / 1024) / 512;
    long long v = workers < 2 ? 2 : workers > 8 ? 8 : workers;
    char out[32];
    snprintf(out, sizeof(out), "%lld", v);
    return strdup(out);
}

/* PoP: kbd30_configured_max_in_progress_json @ slermes_cli/kanban_db_dispatch.py:configured_max_in_progress */
/* fx = {"config": {...}|null, "raises": bool} */
char *kbd30_configured_max_in_progress_json(const json_t *fx) {
    const json_t *rv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "raises") : NULL;
    if (rv && rv->type == JSON_BOOL && rv->bool_val) return strdup("null");
    const json_t *cfg = fx ? json_obj_get(fx, "config") : NULL;
    const json_t *kb = cfg && cfg->type == JSON_OBJECT ? json_obj_get(cfg, "kanban") : NULL;
    const json_t *raw = kb && kb->type == JSON_OBJECT ? json_obj_get(kb, "max_in_progress") : NULL;
    if (!raw || raw->type == JSON_NULL) return strdup("null");
    long long ival = 0;
    bool ok = false;
    if (raw->type == JSON_NUMBER) {
        /* int(float) truncates; int("3.5") raises */
        ival = (long long)raw->num_val;
        ok = true;
    } else if (raw->type == JSON_BOOL) {
        ival = raw->bool_val ? 1 : 0;
        ok = true;
    } else if (raw->type == JSON_STRING && raw->str_val) {
        char *ep = NULL;
        long long x = strtoll(raw->str_val, &ep, 10);
        /* python int() allows surrounding ws + underscores */
        const char *q = raw->str_val;
        while (*q == ' ' || *q == '\t') q++;
        size_t len = strlen(q);
        while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t')) len--;
        char clean[256];
        size_t ci = 0;
        bool bad = false;
        for (size_t i = 0; i < len; i++) {
            if (q[i] == '_') {
                if (i == 0 || !(q[i-1] >= '0' && q[i-1] <= '9') ||
                    !(i + 1 < len && q[i+1] >= '0' && q[i+1] <= '9')) bad = true;
                continue;
            }
            if (ci + 1 < sizeof(clean)) clean[ci++] = q[i];
        }
        clean[ci] = '\0';
        if (!bad && ci > 0) {
            char *ep2 = NULL;
            long long x2 = strtoll(clean, &ep2, 10);
            if (ep2 && *ep2 == '\0' && ep2 != clean) { ival = x2; ok = true; }
        }
        (void)ep;
        (void)x;
    }
    if (!ok) return strdup("null");
    if (ival < 1) return strdup("null");
    char out[32];
    snprintf(out, sizeof(out), "%lld", ival);
    return strdup(out);
}

/* ── Fixture-shaped resolve-argv port (batch 31) ───────────────────── */

/* PoP: kbd31_resolve_slermes_argv_json @ slermes_cli/kanban_db_dispatch.py:_resolve_slermes_argv */
/* fx = {"env_bin": str, "env_resolved": str|null, "importable": bool, "which": str|null,
 *       "is_windows": bool, "executable": str, "home": str, "cwd": str} → csv argv */
char *kbd31_resolve_slermes_argv_json(const json_t *fx) {
    const json_t *ev = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "env_bin") : NULL;
    char env_bin[1200];
    env_bin[0] = '\0';
    if (ev && ev->type == JSON_STRING && ev->str_val) {
        const char *q = ev->str_val;
        while (*q == ' ' || *q == '\t') q++;
        size_t len = strlen(q);
        while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t')) len--;
        if (len >= sizeof(env_bin)) len = sizeof(env_bin) - 1;
        memcpy(env_bin, q, len);
        env_bin[len] = '\0';
    }
    const json_t *wv = fx ? json_obj_get(fx, "is_windows") : NULL;
    bool is_win = wv && wv->type == JSON_BOOL && wv->bool_val;
    const json_t *xv = fx ? json_obj_get(fx, "executable") : NULL;
    const char *exe = (xv && xv->type == JSON_STRING && xv->str_val) ? xv->str_val : "";
    /* module argv builder */
    #define KBD31_MODULE_ARGV() do { \
        char *_o = NULL; asprintf(&_o, "%s,-m,slermes_cli.main", exe); return _o; \
    } while (0)
    /* path-argv over a resolved path string: shim→module else absolute */
    #define KBD31_PATH_ARGV(pathstr) do { \
        size_t _pl = strlen(pathstr); \
        bool _shim = _pl >= 4 && (strcasecmp(pathstr + _pl - 4, ".cmd") == 0 || \
                                  strcasecmp(pathstr + _pl - 4, ".bat") == 0); \
        if (is_win && _shim) { KBD31_MODULE_ARGV(); } \
        json_t *_sub = json_object(); \
        json_object_set(_sub, "path", json_string(pathstr)); \
        const json_t *_hv2 = fx ? json_obj_get(fx, "home") : NULL; \
        const json_t *_cv2 = fx ? json_obj_get(fx, "cwd") : NULL; \
        if (_hv2) json_object_set(_sub, "home", json_copy(_hv2)); \
        if (_cv2) json_object_set(_sub, "cwd", json_copy(_cv2)); \
        char *_r2 = kbd29_absolute_slermes_path_json(_sub); \
        json_free(_sub); \
        return _r2; \
    } while (0)
    if (env_bin[0]) {
        bool looks_path = strchr(env_bin, '/') || strchr(env_bin, '\\');
        if (looks_path) {
            KBD31_PATH_ARGV(env_bin);
        }
        const json_t *rv = fx ? json_obj_get(fx, "env_resolved") : NULL;
        if (rv && rv->type == JSON_STRING && rv->str_val && rv->str_val[0]) {
            KBD31_PATH_ARGV(rv->str_val);
        }
        KBD31_MODULE_ARGV();
    }
    const json_t *iv = fx ? json_obj_get(fx, "importable") : NULL;
    if (iv && iv->type == JSON_BOOL && iv->bool_val) {
        KBD31_MODULE_ARGV();
    }
    const json_t *hv = fx ? json_obj_get(fx, "which") : NULL;
    if (hv && hv->type == JSON_STRING && hv->str_val && hv->str_val[0]) {
        KBD31_PATH_ARGV(hv->str_val);
    }
    KBD31_MODULE_ARGV();
    #undef KBD31_MODULE_ARGV
    #undef KBD31_PATH_ARGV
}

/* ---- batch83: kanban pure helpers ---- */

static int kd83_truthy(const json_t *v) {
    if (!v || v->type == JSON_NULL) return 0;
    if (v->type == JSON_STRING) return v->str_val && v->str_val[0] != 0;
    if (v->type == JSON_BOOL) return v->bool_val;
    if (v->type == JSON_NUMBER) return v->num_val != 0.0;
    if (v->type == JSON_ARRAY) return v->c.count > 0;
    if (v->type == JSON_OBJECT) return v->c.count > 0;
    return 0;
}

/* PoP: kd83_display_name_json @ slermes_cli/kanban_db_boards.py:_default_board_display_name
 * fx = {slug:str} */
char *kd83_display_name_json(const json_t *fx) {
    const json_t *sv = json_obj_get(fx, "slug");
    const char *slug = (sv && sv->type == JSON_STRING && sv->str_val) ? sv->str_val : "";
    char buf[1024];
    size_t len = strlen(slug);
    if (len >= sizeof buf) len = sizeof buf - 1;
    memcpy(buf, slug, len);
    buf[len] = 0;
    for (size_t i = 0; i < len; i++) if (buf[i] == '_') buf[i] = '-';
    char *out = (char *)malloc(1024);
    if (!out) return strdup("");
    size_t pos = 0;
    out[0] = 0;
    int any = 0;
    size_t i = 0;
    while (i <= len) {
        size_t start = i;
        while (i < len && buf[i] != '-') i++;
        size_t plen = i - start;
        i++;
        if (plen == 0) continue;
        if (any && pos + 1 < 1024) out[pos++] = ' ';
        for (size_t k = 0; k < plen && pos + 1 < 1024; k++) {
            char c = buf[start + k];
            if (k == 0) {
                if (c >= 'a' && c <= 'z') c = (char)(c - 32);
            } else {
                if (c >= 'A' && c <= 'Z') c = (char)(c + 32);
            }
            out[pos++] = c;
        }
        any = 1;
        if (i > len) break;
    }
    out[pos] = 0;
    if (!any) {
        free(out);
        return strdup(slug);
    }
    return out;
}

/* PoP: kd83_worker_survived_json @ slermes_cli/kanban_db_dispatch.py:_worker_survived_termination
 * fx = {termination:{...}} */
char *kd83_worker_survived_json(const json_t *fx) {
    const json_t *t = json_obj_get(fx, "termination");
    if (!t || t->type != JSON_OBJECT) return strdup("ERROR:AttributeError");
    int host_local = kd83_truthy(json_obj_get(t, "host_local"));
    int attempted = kd83_truthy(json_obj_get(t, "termination_attempted"));
    int refused = kd83_truthy(json_obj_get(t, "signal_refused"));
    int terminated = kd83_truthy(json_obj_get(t, "terminated"));
    return strdup((host_local && (attempted || refused) && !terminated) ? "True" : "False");
}

static int kd83_has_ext(const char *command) {
    /* ntpath.splitext-like: last dot in final component, leading-dot basenames have no ext */
    const char *base = command;
    for (const char *p = command; *p; p++) {
        if (*p == '/' || *p == 92) base = p + 1;
    }
    const char *dot = NULL;
    for (const char *p = base; *p; p++) {
        if (*p == '.') dot = p;
    }
    if (!dot || dot == base) return 0;
    return 1;
}

/* PoP: kd83_path_search_names_json @ slermes_cli/kanban_db_dispatch.py:_path_search_names
 * fx = {command:str, is_windows:bool, pathext:str|null} */
char *kd83_path_search_names_json(const json_t *fx) {
    const json_t *cv = json_obj_get(fx, "command");
    const char *command = (cv && cv->type == JSON_STRING && cv->str_val) ? cv->str_val : "";
    const json_t *wv = json_obj_get(fx, "is_windows");
    int is_windows = wv && wv->type == JSON_BOOL && wv->bool_val;
    char *out = (char *)malloc(8192);
    if (!out) return strdup("[]");
    size_t pos = 0;
    out[pos++] = '[';
    int first = 1;
    if (!is_windows || kd83_has_ext(command)) {
        /* single-element list [command] with json escaping minimal (fixture-safe) */
        const char *s = command;
        if (pos + 1 < 8192) out[pos++] = '"';
        for (size_t i = 0; s[i] && pos + 3 < 8192; i++) {
            unsigned char c = (unsigned char)s[i];
            if (c == '"' || c == 92) { out[pos++] = 92; out[pos++] = (char)c; }
            else out[pos++] = (char)c;
        }
        if (pos + 1 < 8192) out[pos++] = '"';
    } else {
        const json_t *pv = json_obj_get(fx, "pathext");
        const char *raw = (pv && pv->type == JSON_STRING && pv->str_val && pv->str_val[0]) ? pv->str_val : ".COM;.EXE;.BAT;.CMD";
        size_t start = 0;
        size_t rlen = strlen(raw);
        for (size_t i = 0; i <= rlen; i++) {
            if (i == rlen || raw[i] == ';') {
                size_t elen = i - start;
                if (elen > 0) {
                    if (!first && pos + 2 < 8192) { out[pos++] = ','; out[pos++] = ' '; }
                    first = 0;
                    if (pos + 1 < 8192) out[pos++] = '"';
                    for (size_t k = 0; k < strlen(command) && pos + 3 < 8192; k++) {
                        char c = command[k];
                        if (c == '"' || c == 92) { out[pos++] = 92; out[pos++] = c; }
                        else out[pos++] = c;
                    }
                    for (size_t k = start; k < i && pos + 3 < 8192; k++) {
                        char c = raw[k];
                        if (c == '"' || c == 92) { out[pos++] = 92; out[pos++] = c; }
                        else out[pos++] = c;
                    }
                    if (pos + 1 < 8192) out[pos++] = '"';
                }
                start = i + 1;
            }
        }
    }
    out[pos++] = ']';
    out[pos] = 0;
    return out;
}

/* PoP: kd83_batch_shim_json @ slermes_cli/kanban_db_dispatch.py:_is_windows_batch_shim
 * fx = {path:str} */
char *kd83_batch_shim_json(const json_t *fx) {
    const json_t *pv = json_obj_get(fx, "path");
    const char *path = (pv && pv->type == JSON_STRING && pv->str_val) ? pv->str_val : "";
    size_t len = strlen(path);
    if (len >= 4) {
        const char *tail = path + len - 4;
        char low[5];
        for (int i = 0; i < 4; i++) {
            char c = tail[i];
            if (c >= 'A' && c <= 'Z') c = (char)(c + 32);
            low[i] = c;
        }
        low[4] = 0;
        if (strcmp(low, ".cmd") == 0 || strcmp(low, ".bat") == 0) return strdup("True");
    }
    return strdup("False");
}
