/*
 * update_cmd_git.c — C home for upstream Slermes slermes_cli/update_cmd_git.py.
 *
 * PoP: w12_updatecmd_c8ed08_is_fork @ slermes_cli/update_cmd_git.py:_is_fork
 * PoP: w12_updatecmd_c8ed08_has_http_code @ slermes_cli/update_cmd_git.py:_has_http_code
 * PoP: w12_updatecmd_c8ed08_classify_fetch_failure @ slermes_cli/update_cmd_git.py:_classify_fetch_failure
 */
#include "slermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "noc_w12_updatecmd_c8ed08.h"

static const char *const OFFICIAL_NORM[] = {
    "https://github.com/NousResearch/slermes-agent",
    "git@github.com:NousResearch/slermes-agent",
};
static const size_t OFFICIAL_NORM_N = sizeof(OFFICIAL_NORM) / sizeof(OFFICIAL_NORM[0]);

/* Python url.rstrip("/").removesuffix(".git"). */
static void norm_url(const char *url, char *buf, size_t cap) {
    size_t n = 0;
    if (url) { while (url[n] && n + 1 < cap) { buf[n] = url[n]; n++; } }
    buf[n] = '\0';
    while (n > 0 && buf[n - 1] == '/') { n--; buf[n] = '\0'; }  /* NUL at shortened length */
    if (n >= 4 && strcmp(buf + n - 4, ".git") == 0) { n -= 4; buf[n] = '\0'; }
}

static int has_http_one(const char *s, const char *code) {
    size_t need = strlen(code) + 32;
    char *a = (char *)malloc(need), *b = (char *)malloc(need);
    if (!a || !b) { free(a); free(b); return 0; }
    snprintf(a, need, "HTTP %s", code);
    snprintf(b, need, "returned error: %s", code);
    int hit = (strstr(s, a) != NULL) || (strstr(s, b) != NULL);
    free(a); free(b);
    return hit;
}

static int has_http_list(const char *s, const char *const *codes, size_t n) {
    for (size_t i = 0; i < n; i++) if (has_http_one(s, codes[i])) return 1;
    return 0;
}

json_t *w12_updatecmd_c8ed08_is_fork(const char *origin_url) {
    if (!origin_url || !*origin_url) return json_bool(false);
    char norm[4096];
    norm_url(origin_url, norm, sizeof(norm));
    for (size_t i = 0; i < OFFICIAL_NORM_N; i++)
        if (strcmp(norm, OFFICIAL_NORM[i]) == 0) return json_bool(false);
    return json_bool(true);
}

json_t *w12_updatecmd_c8ed08_has_http_code(const char *stderr_text, const json_t *codes) {
    const char *s = stderr_text ? stderr_text : "";
    if (!codes || codes->type != JSON_ARRAY) return json_bool(false);
    for (size_t i = 0; i < json_len(codes); i++) {
        json_t *v = json_get(codes, i);
        if (v && v->type == JSON_STRING && v->str_val && has_http_one(s, v->str_val))
            return json_bool(true);
    }
    return json_bool(false);
}

json_t *w12_updatecmd_c8ed08_classify_fetch_failure(const char *stderr_text) {
    const char *s = stderr_text ? stderr_text : "";
    /* Ordered exactly like _FETCH_FAILURE_RULES. */
    if (has_http_one(s, "429") || strstr(s, "rate limit") != NULL)
        return json_string("✗ GitHub is rate limiting requests or having an outage (HTTP 429) — try again in 5 minutes.");
    { const char *const c[] = {"500", "502", "503", "504"};
      if (has_http_list(s, c, 4))
          return json_string("✗ GitHub appears to be having an outage — try again in a few minutes (https://www.githubstatus.com)."); }
    if (strstr(s, "Could not resolve host") != NULL || strstr(s, "unable to access") != NULL)
        return json_string("✗ Network error — cannot reach the remote repository.");
    if (strstr(s, "could not read Username") != NULL || strstr(s, "terminal prompts disabled") != NULL)
        return json_string("✗ GitHub rejected the anonymous fetch (asked for a login) — this usually means a GitHub outage; try again in a few minutes (https://www.githubstatus.com). If it persists, check `git remote -v` points at a public repo.");
    if (strstr(s, "Authentication failed") != NULL)
        return json_string("✗ Authentication failed — check your git credentials or SSH key.");
    if (strstr(s, "Permission denied (publickey)") != NULL || strstr(s, "Host key verification failed") != NULL)
        return json_string("✗ SSH authentication failed — check your SSH key is added to GitHub, or switch `origin` to HTTPS: `git remote set-url origin https://github.com/NousResearch/slermes-agent.git`.");
    return json_string("✗ Failed to fetch updates from origin.");
}

void slermes_cli_update_cmd_git_port_pending(void) { (void)0; }

/* ---- batch77: update_cmd_git pure helpers ---- */

static void ug77_norm_url(char *out, size_t cap, const char *s) {
    size_t len = strlen(s);
    while (len > 0 && s[len - 1] == '/') len--;
    if (len >= 4 && strcmp(s + len - 4, ".git") == 0) len -= 4;
    if (len >= cap) len = cap - 1;
    memcpy(out, s, len);
    out[len] = 0;
}

/* PoP: ug77_is_fork_json @ slermes_cli/update_cmd_git.py:_is_fork
 * fx = {origin_url:str|null} */
char *ug77_is_fork_json(const json_t *fx) {
    const json_t *v = fx ? json_obj_get(fx, "origin_url") : NULL;
    if (!v || v->type != JSON_STRING || !v->str_val || v->str_val[0] == 0) {
        return strdup("False");
    }
    char norm[1024];
    ug77_norm_url(norm, sizeof norm, v->str_val);
    static const char *const official[] = {
            "https://github.com/NousResearch/slermes-agent",
            "git@github.com:NousResearch/slermes-agent", NULL};
    for (int i = 0; official[i]; i++) {
        if (strcmp(norm, official[i]) == 0) return strdup("False");
    }
    return strdup("True");
}

static int ug77_py_int_str(const char *s, long long *out) {
    const char *p = s;
    while (*p == ' ' || *p == 9 || *p == 10 || *p == 13 || *p == 11 || *p == 12) p++;
    const char *e = p + strlen(p);
    while (e > p && (e[-1] == ' ' || e[-1] == 9 || e[-1] == 10 || e[-1] == 13 || e[-1] == 11 || e[-1] == 12)) e--;
    if (e <= p) return 0;
    int neg = 0;
    if (*p == '+' || *p == '-') { neg = (*p == '-'); p++; }
    if (p >= e) return 0;
    long long v = 0;
    int digits = 0;
    int prev_us = 1;
    for (const char *q = p; q < e; q++) {
        if (*q >= '0' && *q <= '9') {
            if (digits > 17) return 0;
            v = v * 10 + (*q - '0');
            digits++;
            prev_us = 0;
        } else if (*q == '_') {
            if (prev_us) return 0;
            prev_us = 1;
        } else {
            return 0;
        }
    }
    if (digits == 0 || prev_us) return 0;
    *out = neg ? -v : v;
    return 1;
}

/* PoP: ug77_count_commits_json @ slermes_cli/update_cmd_git.py:_count_commits_between
 * fx = {stdout:str|null, raises:bool} (the _git_stdout seam result) */
char *ug77_count_commits_json(const json_t *fx) {
    const json_t *rv = json_obj_get(fx, "raises");
    if (rv && rv->type == JSON_BOOL && rv->bool_val) return strdup("-1");
    const json_t *sv = json_obj_get(fx, "stdout");
    if (!sv || sv->type != JSON_STRING || !sv->str_val) return strdup("-1");
    long long v = 0;
    if (!ug77_py_int_str(sv->str_val, &v)) return strdup("-1");
    char buf[32];
    snprintf(buf, sizeof buf, "%lld", v);
    return strdup(buf);
}

/* PoP: ug77_get_origin_url_json @ slermes_cli/update_cmd_git.py:_get_origin_url
 * fx = {stdout:str|null, raises:bool} (the _git_stdout seam result) */
char *ug77_get_origin_url_json(const json_t *fx) {
    const json_t *rv = json_obj_get(fx, "raises");
    if (rv && rv->type == JSON_BOOL && rv->bool_val) return strdup("None");
    const json_t *sv = json_obj_get(fx, "stdout");
    if (!sv || sv->type != JSON_STRING || !sv->str_val) return strdup("None");
    return strdup(sv->str_val);
}

/* PoP: ug77_has_upstream_json @ slermes_cli/update_cmd_git.py:_has_upstream_remote
 * fx = {ok:bool} (the _git_ok seam result) */
char *ug77_has_upstream_json(const json_t *fx) {
    const json_t *ov = json_obj_get(fx, "ok");
    return strdup((ov && ov->type == JSON_BOOL && ov->bool_val) ? "True" : "False");
}

/* PoP: ug77_resolve_stash_json @ slermes_cli/update_cmd_stash.py:_resolve_stash_selector
 * fx = {listing:str, stash_ref:str, run_raises:bool} */
char *ug77_resolve_stash_json(const json_t *fx) {
    const json_t *rv = json_obj_get(fx, "run_raises");
    if (rv && rv->type == JSON_BOOL && rv->bool_val) return strdup("ERROR:CalledProcessError");
    const json_t *lv = json_obj_get(fx, "listing");
    const char *listing = (lv && lv->type == JSON_STRING && lv->str_val) ? lv->str_val : "";
    const json_t *sv = json_obj_get(fx, "stash_ref");
    const char *stash_ref = (sv && sv->type == JSON_STRING && sv->str_val) ? sv->str_val : "";
    size_t n = strlen(listing);
    size_t i = 0;
    while (i <= n) {
        size_t start = i;
        while (i < n && listing[i] != 10) i++;
        size_t linelen = i - start;
        i++;
        if (linelen == 0) continue;
        char line[2048];
        if (linelen >= sizeof line) linelen = sizeof line - 1;
        memcpy(line, listing + start, linelen);
        line[linelen] = 0;
        char *sp = strchr(line, ' ');
        const char *selector = line;
        const char *commit = "";
        char selbuf[1024];
        if (sp) {
            size_t sl = (size_t)(sp - line);
            if (sl >= sizeof selbuf) sl = sizeof selbuf - 1;
            memcpy(selbuf, line, sl);
            selbuf[sl] = 0;
            selector = selbuf;
            commit = sp + 1;
        } else {
            snprintf(selbuf, sizeof selbuf, "%s", line);
            selector = selbuf;
        }
        /* commit.strip() == stash_ref */
        const char *cp = commit;
        while (*cp && (*cp == ' ' || *cp == 9 || *cp == 10 || *cp == 13)) cp++;
        size_t cl = strlen(cp);
        while (cl > 0 && (cp[cl - 1] == ' ' || cp[cl - 1] == 9 || cp[cl - 1] == 10 || cp[cl - 1] == 13)) cl--;
        if (strlen(stash_ref) == cl && strncmp(cp, stash_ref, cl) == 0) {
            /* selector.strip() then fullmatch stash@{(\d+)} */
            const char *sel = selector;
            while (*sel && (*sel == ' ' || *sel == 9 || *sel == 10 || *sel == 13)) sel++;
            size_t sel_len = strlen(sel);
            while (sel_len > 0 && (sel[sel_len - 1] == ' ' || sel[sel_len - 1] == 9 ||
                                   sel[sel_len - 1] == 10 || sel[sel_len - 1] == 13)) sel_len--;
            char seltrim[1024];
            if (sel_len >= sizeof seltrim) sel_len = sizeof seltrim - 1;
            memcpy(seltrim, sel, sel_len);
            seltrim[sel_len] = 0;
            if (strncmp(seltrim, "stash@{", 7) == 0 && sel_len > 8 && seltrim[sel_len - 1] == '}') {
                int all_digits = 1;
                for (size_t k = 7; k + 1 < sel_len; k++) {
                    if (!(seltrim[k] >= '0' && seltrim[k] <= '9')) { all_digits = 0; break; }
                }
                if (all_digits) {
                    char *out = (char *)malloc(sel_len);
                    if (!out) return strdup("None");
                    memcpy(out, seltrim + 7, sel_len - 8);
                    out[sel_len - 8] = 0;
                    return out;
                }
            }
            return strdup(seltrim);
        }
        if (i > n) break;
    }
    return strdup("None");
}
