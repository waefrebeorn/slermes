/*
 * slermes_constants_scratch.c — faithful C11 port of the pure predicates and
 * idle-scan decision in upstream Slermes slermes_constants_scratch.py
 * (gate w5_slermesconst_d195ca).
 *
 * PoP: w5_slermesconst_d195ca_under @ slermes_constants_scratch.py:_under
 * PoP: w5_slermesconst_d195ca_same_birth @ slermes_constants_scratch.py:_same_birth
 * PoP: w5_slermesconst_d195ca_scan_subtree @ slermes_constants_scratch.py:_scan_subtree
 * PoP: w5_slermesconst_d195ca_subtree_touch_state @ slermes_constants_scratch.py:subtree_touch_state
 *
 * Filesystem listing/stat and process lookup are injected from the fixture so
 * the stop-at-first-recent walk, hardlink exclusion and symlink rules can be
 * compared deterministically without touching disk or processes.
 */
#include "noc_w5_slermesconst_d195ca.h"
#include "slermes_json.h"
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct json_t *w5_slermesconst_d195ca_under(const char *path, const char *root, const char *sep) {
    char rbuf[8192], prefix[8192];
    size_t n, plen;
    char sc;
    if (!path) path = "";
    if (!root) root = "";
    sc = (sep && *sep) ? sep[0] : '/';
    if (!strcmp(path, root)) return json_bool(1);
    n = strlen(root);
    if (n >= sizeof(rbuf)) n = sizeof(rbuf) - 1;
    memcpy(rbuf, root, n);
    rbuf[n] = '\0';
    while (n > 0 && rbuf[n-1] == sc) rbuf[--n] = '\0';
    plen = (size_t)snprintf(prefix, sizeof(prefix), "%s%c", rbuf, sc);
    if (plen >= sizeof(prefix)) return json_bool(0);
    return json_bool(strncmp(path, prefix, plen) == 0 ? 1 : 0);
}

struct json_t *w5_slermesconst_d195ca_same_birth(double now, double started, int has_proc) {
    if (has_proc) return json_bool(now == started ? 1 : 0);
    return json_bool(fabs(now - started) < 2.0 ? 1 : 0);
}

/* Mirrors _scan_subtree: (state, denied_dir). */
static void w5c_scan(const struct json_t *in, const char **out_state, const char **out_denied) {
    const struct json_t *entries = json_obj_get((struct json_t *)in, "entries");
    const char *path = json_get_str(in, "path", "");
    double cutoff = json_get_num(in, "cutoff", 0.0);
    int root_ok = json_get_bool(in, "root_stat_ok", true) ? 1 : 0;
    double root_mtime = json_get_num(in, "root_mtime", 0.0);
    int root_dir = json_get_bool(in, "root_is_dir", true) ? 1 : 0;
    int root_symlink = json_get_bool(in, "root_is_symlink", false) ? 1 : 0;
    const char *stack[512];
    size_t sp = 0;

    *out_denied = NULL;
    if (!root_ok) { *out_state = "scan-failed"; return; }
    if (root_mtime >= cutoff) { *out_state = "touched"; return; }
    if (!root_dir || root_symlink) { *out_state = "idle"; return; }

    stack[sp++] = path;
    while (sp > 0) {
        const char *current = stack[--sp];
        for (size_t i = 0; entries && entries->type == JSON_ARRAY && i < json_len(entries); i++) {
            const struct json_t *e = json_get(entries, i);
            const char *edir;
            if (!e || e->type != JSON_OBJECT) continue;
            edir = json_get_str(e, "dir", "");
            if (strcmp(edir, current)) continue;
            if (json_get_bool(e, "scandir_fail", false)) {
                *out_state = "scan-failed";
                *out_denied = json_get_bool(e, "perm_err", false) ? current : NULL;
                return;
            }
            if (!json_get_bool(e, "stat_ok", true)) {
                *out_state = "scan-failed";
                *out_denied = json_get_bool(e, "perm_err", false) ? current : NULL;
                return;
            }
            {
                double mtime = json_get_num(e, "mtime", 0.0);
                int nlink = (int)json_get_num(e, "nlink", 1.0);
                int is_file = json_get_bool(e, "is_file", false) ? 1 : 0;
                int is_dir = json_get_bool(e, "is_dir", false) ? 1 : 0;
                if (mtime >= cutoff && !(nlink > 1 && is_file)) {
                    *out_state = "touched";
                    *out_denied = NULL;
                    return;
                }
                if (is_dir && sp < 511) stack[sp++] = json_get_str(e, "path", "");
            }
        }
    }
    *out_state = "idle";
}

struct json_t *w5_slermesconst_d195ca_scan_subtree(const struct json_t *in) {
    const char *state = "idle", *denied = NULL;
    struct json_t *out;
    w5c_scan(in, &state, &denied);
    out = json_object();
    json_set(out, "state", json_string(state));
    json_set(out, "denied_dir", denied ? json_string(denied) : json_null());
    return out;
}

struct json_t *w5_slermesconst_d195ca_subtree_touch_state(const struct json_t *in) {
    const char *state = "idle", *denied = NULL;
    (void)denied;
    w5c_scan(in, &state, &denied);
    return json_string(state);
}

/* ── Fixture-shaped model-variant + reasoning ports ────────────────── */

static void hc_add_variant(char list[][700], size_t *n, size_t maxn, const char *v) {
    if (!v || !*v) return;
    for (size_t i = 0; i < *n; i++)
        if (strcmp(list[i], v) == 0) return;
    if (*n < maxn) snprintf(list[(*n)++], 700, "%s", v);
}

/* re.sub(r'(\d)-(\d)', r'\1.\2', s) single pass */
static void hc_dash_to_dot(const char *s, char *out, size_t outsz) {
    size_t pos = 0;
    size_t i = 0;
    size_t len = strlen(s);
    while (i < len) {
        if (i + 2 < len && s[i] >= '0' && s[i] <= '9' && s[i+1] == '-' &&
            s[i+2] >= '0' && s[i+2] <= '9') {
            if (pos + 1 < outsz) out[pos++] = s[i];
            if (pos + 1 < outsz) out[pos++] = '.';
            if (pos + 1 < outsz) out[pos++] = s[i+2];
            i += 3;
        } else {
            if (pos + 1 < outsz) out[pos++] = s[i];
            i++;
        }
    }
    out[pos] = '\0';
}

static void hc_dot_to_dash(const char *s, char *out, size_t outsz) {
    size_t pos = 0;
    size_t i = 0;
    size_t len = strlen(s);
    while (i < len) {
        if (i + 2 < len && s[i] >= '0' && s[i] <= '9' && s[i+1] == '.' &&
            s[i+2] >= '0' && s[i+2] <= '9') {
            if (pos + 1 < outsz) out[pos++] = s[i];
            if (pos + 1 < outsz) out[pos++] = '-';
            if (pos + 1 < outsz) out[pos++] = s[i+2];
            i += 3;
        } else {
            if (pos + 1 < outsz) out[pos++] = s[i];
            i++;
        }
    }
    out[pos] = '\0';
}

static void hc_add_derivatives(char list[][700], size_t *n, size_t maxn, const char *s) {
    char dashed[700], dotted[700], t1[700], t2[700], t3[700], t4[700];
    size_t pos = 0;
    for (const char *q = s; *q && pos + 1 < sizeof(dashed); q++)
        dashed[pos++] = (*q == '.') ? '-' : *q;
    dashed[pos] = '\0';
    pos = 0;
    for (const char *q = s; *q && pos + 1 < sizeof(dotted); q++)
        dotted[pos++] = (*q == '-') ? '.' : *q;
    dotted[pos] = '\0';
    hc_dash_to_dot(s, t1, sizeof(t1));
    hc_dot_to_dash(s, t2, sizeof(t2));
    hc_dash_to_dot(dashed, t3, sizeof(t3));
    hc_dot_to_dash(dotted, t4, sizeof(t4));
    hc_add_variant(list, n, maxn, s);
    hc_add_variant(list, n, maxn, dashed);
    hc_add_variant(list, n, maxn, dotted);
    hc_add_variant(list, n, maxn, t1);
    hc_add_variant(list, n, maxn, t2);
    hc_add_variant(list, n, maxn, t3);
    hc_add_variant(list, n, maxn, t4);
}

/* PoP: hc_canonical_variants_json @ slermes_constants.py:_canonical_model_variants */
/* fx = {"model": str} → comma-joined variants */
char *hc_canonical_variants_json(const json_t *fx) {
    const json_t *mv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "model") : NULL;
    const char *model = (mv && mv->type == JSON_STRING && mv->str_val) ? mv->str_val : "";
    static char list[1024][700];
    size_t n = 0;
    hc_add_derivatives(list, &n, 1024, model);
    /* split('/') parts */
    {
        char copy[700];
        snprintf(copy, sizeof(copy), "%s", model);
        char *parts[16];
        size_t nparts = 0;
        char *start = copy;
        for (char *q = copy;; q++) {
            if (*q == '/' || *q == '\0') {
                bool last = (*q == '\0');
                *q = '\0';
                if (nparts < 16) parts[nparts++] = start;
                if (last) break;
                start = q + 1;
            }
        }
        if (nparts >= 2) hc_add_derivatives(list, &n, 1024, parts[nparts - 1]);
        if (nparts >= 3) {
            char joined[700];
            joined[0] = '\0';
            for (size_t i = 1; i < nparts; i++) {
                if (i > 1) strncat(joined, "/", sizeof(joined) - strlen(joined) - 1);
                strncat(joined, parts[i], sizeof(joined) - strlen(joined) - 1);
            }
            hc_add_derivatives(list, &n, 1024, joined);
        }
    }
    static const char *const KNOWN[] = {
        "anthropic", "openai", "google", "openrouter", "groq", "mistral",
        "xai", "cohere", "perplexity", "together", "fireworks", "deepseek", NULL};
    {
        size_t snap = n;
        for (size_t i = 0; i < snap; i++) {
            if (strchr(list[i], '/')) continue;
            char v[700];
            snprintf(v, sizeof(v), "%s", list[i]);
            for (int p = 0; KNOWN[p]; p++) {
                char cand[750];
                snprintf(cand, sizeof(cand), "%s/%s", KNOWN[p], v);
                hc_add_variant(list, &n, 1024, cand);
            }
        }
    }
    static const char *const AGGS[] = {
        "openrouter", "opencode", "fireworks", "groq", "together", NULL};
    {
        size_t snap = n;
        for (size_t i = 0; i < snap; i++) {
            size_t slashes = 0;
            for (const char *q = list[i]; *q; q++) if (*q == '/') slashes++;
            if (slashes != 1) continue;
            char v[700];
            snprintf(v, sizeof(v), "%s", list[i]);
            for (int p = 0; AGGS[p]; p++) {
                char cand[750];
                snprintf(cand, sizeof(cand), "%s/%s", AGGS[p], v);
                hc_add_variant(list, &n, 1024, cand);
            }
        }
    }
    char *out = NULL;
    size_t len = 0, cap = 0;
    for (size_t i = 0; i < n; i++) {
        if (len) {
            if (len + 2 > cap) { cap = (len + 2) * 2 + 64; out = (char *)realloc(out, cap); }
            out[len++] = ',';
            out[len] = '\0';
        }
        size_t vl = strlen(list[i]);
        if (len + vl + 1 > cap) { cap = (len + vl + 1) * 2 + 64; out = (char *)realloc(out, cap); }
        memcpy(out + len, list[i], vl);
        len += vl;
        out[len] = '\0';
    }
    return out ? out : strdup("");
}

/* parse_reasoning_effort → render "enabled=<0/1>|effort=<level>" or "null" */
static bool hc_parse_effort(const json_t *effort, char *render, size_t rendersz) {
    render[0] = '\0';
    if (!effort || effort->type == JSON_NULL) return false;
    if (effort->type == JSON_BOOL && effort->bool_val) return false;
    if (effort->type == JSON_OBJECT) {
        const json_t *en = json_obj_get(effort, "enabled");
        /* effort.get("enabled", True) is False — identity check: only JSON false */
        if (en && en->type == JSON_BOOL && !en->bool_val) {
            snprintf(render, rendersz, "0|");
            return true;
        }
        const json_t *ef = json_obj_get(effort, "effort");
        char lvl[300];
        lvl[0] = '\0';
        bool falsy = !ef || ef->type == JSON_NULL ||
                     (ef->type == JSON_BOOL && !ef->bool_val) ||
                     (ef->type == JSON_NUMBER && ef->num_val == 0.0) ||
                     (ef->type == JSON_STRING && !(ef->str_val && ef->str_val[0]));
        if (!falsy) {
            if (ef->type == JSON_STRING) snprintf(lvl, sizeof(lvl), "%s", ef->str_val);
            else if (ef->type == JSON_NUMBER) snprintf(lvl, sizeof(lvl), "%.17g", ef->num_val);
            else if (ef->type == JSON_BOOL) snprintf(lvl, sizeof(lvl), "True");
        }
        /* str.strip() */
        const char *q = lvl;
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
        size_t ll = strlen(q);
        while (ll > 0 && (q[ll-1] == ' ' || q[ll-1] == '\t' ||
                           q[ll-1] == '\n' || q[ll-1] == '\r')) ll--;
        if (ll == 0) return false;
        char clean[300];
        if (ll >= sizeof(clean)) ll = sizeof(clean) - 1;
        memcpy(clean, q, ll);
        clean[ll] = '\0';
        snprintf(render, rendersz, "1|%s", clean);
        return true;
    }
    /* str(effort).strip().lower() */
    char buf[300];
    if (effort->type == JSON_STRING) snprintf(buf, sizeof(buf), "%s", effort->str_val ? effort->str_val : "");
    else if (effort->type == JSON_BOOL) snprintf(buf, sizeof(buf), "False");
    else if (effort->type == JSON_NUMBER) {
        double x = effort->num_val;
        if (x == (double)(long long)x && x > -9.0e18 && x < 9.0e18)
            snprintf(buf, sizeof(buf), "%lld", (long long)x);
        else
            snprintf(buf, sizeof(buf), "%.17g", x);
    } else return false;
    const char *q = buf;
    while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
    size_t ll = strlen(q);
    while (ll > 0 && (q[ll-1] == ' ' || q[ll-1] == '\t' ||
                       q[ll-1] == '\n' || q[ll-1] == '\r')) ll--;
    char low[300];
    size_t pos = 0;
    for (size_t i = 0; i < ll && pos + 1 < sizeof(low); i++) {
        unsigned char c = (unsigned char)q[i];
        low[pos++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
    }
    low[pos] = '\0';
    if (strcmp(low, "none") == 0 || strcmp(low, "false") == 0 ||
        strcmp(low, "disabled") == 0) {
        snprintf(render, rendersz, "0|");
        return true;
    }
    static const char *const VALID[] = {
        "minimal", "low", "medium", "high", "xhigh", "max", "ultra", NULL};
    for (int i = 0; VALID[i]; i++)
        if (strcmp(low, VALID[i]) == 0) {
            snprintf(render, rendersz, "1|%s", low);
            return true;
        }
    return false;
}

/* resolve_per_model_reasoning_effort over raw overrides dict */
static bool hc_per_model(const char *model, const json_t *overrides, char *render, size_t rendersz) {
    render[0] = '\0';
    if (!overrides || overrides->type != JSON_OBJECT || overrides->c.count == 0 ||
        !model || !*model) return false;
    json_t *fxm = json_object();
    json_object_set(fxm, "model", json_string(model));
    /* reuse variant computation via a temp json dump trick: inline compute */
    json_free(fxm);
    static char list[1024][700];
    size_t n = 0;
    hc_add_derivatives(list, &n, 1024, model);
    {
        char copy[700];
        snprintf(copy, sizeof(copy), "%s", model);
        char *parts[16];
        size_t nparts = 0;
        char *start = copy;
        for (char *q2 = copy;; q2++) {
            if (*q2 == '/' || *q2 == '\0') {
                bool last = (*q2 == '\0');
                *q2 = '\0';
                if (nparts < 16) parts[nparts++] = start;
                if (last) break;
                start = q2 + 1;
            }
        }
        if (nparts >= 2) hc_add_derivatives(list, &n, 1024, parts[nparts - 1]);
        if (nparts >= 3) {
            char joined[700];
            joined[0] = '\0';
            for (size_t i = 1; i < nparts; i++) {
                if (i > 1) strncat(joined, "/", sizeof(joined) - strlen(joined) - 1);
                strncat(joined, parts[i], sizeof(joined) - strlen(joined) - 1);
            }
            hc_add_derivatives(list, &n, 1024, joined);
        }
    }
    static const char *const KNOWN[] = {
        "anthropic", "openai", "google", "openrouter", "groq", "mistral",
        "xai", "cohere", "perplexity", "together", "fireworks", "deepseek", NULL};
    {
        size_t snap = n;
        for (size_t i = 0; i < snap; i++) {
            if (strchr(list[i], '/')) continue;
            char v[700];
            snprintf(v, sizeof(v), "%s", list[i]);
            for (int p = 0; KNOWN[p]; p++) {
                char cand[750];
                snprintf(cand, sizeof(cand), "%s/%s", KNOWN[p], v);
                hc_add_variant(list, &n, 1024, cand);
            }
        }
    }
    static const char *const AGGS[] = {
        "openrouter", "opencode", "fireworks", "groq", "together", NULL};
    {
        size_t snap = n;
        for (size_t i = 0; i < snap; i++) {
            size_t slashes = 0;
            for (const char *q2 = list[i]; *q2; q2++) if (*q2 == '/') slashes++;
            if (slashes != 1) continue;
            char v[700];
            snprintf(v, sizeof(v), "%s", list[i]);
            for (int p = 0; AGGS[p]; p++) {
                char cand[750];
                snprintf(cand, sizeof(cand), "%s/%s", AGGS[p], v);
                hc_add_variant(list, &n, 1024, cand);
            }
        }
    }
    for (size_t i = 0; i < n; i++) {
        const json_t *raw = json_obj_get(overrides, list[i]);
        if (raw && hc_parse_effort(raw, render, rendersz)) return true;
    }
    /* reverse lookup */
    for (size_t ki = 0; ki < overrides->c.count; ki++) {
        const char *key = overrides->c.keys ? overrides->c.keys[ki] : "";
        if (!strchr(key, '/')) continue;
        const json_t *raw = overrides->c.items[ki];
        /* key forms of last part (+ parts[1:] if >=3) */
        char copy[700];
        snprintf(copy, sizeof(copy), "%s", key);
        char *parts[16];
        size_t nparts = 0;
        char *start = copy;
        for (char *q2 = copy;; q2++) {
            if (*q2 == '/' || *q2 == '\0') {
                bool last = (*q2 == '\0');
                *q2 = '\0';
                if (nparts < 16) parts[nparts++] = start;
                if (last) break;
                start = q2 + 1;
            }
        }
        static char klist[128][700];
        size_t kn = 0;
        hc_add_derivatives(klist, &kn, 128, parts[nparts - 1]);
        if (nparts >= 3) {
            char joined[700];
            joined[0] = '\0';
            for (size_t i = 1; i < nparts; i++) {
                if (i > 1) strncat(joined, "/", sizeof(joined) - strlen(joined) - 1);
                strncat(joined, parts[i], sizeof(joined) - strlen(joined) - 1);
            }
            hc_add_derivatives(klist, &kn, 128, joined);
        }
        bool hit = false;
        for (size_t i = 0; i < kn && !hit; i++)
            for (size_t j = 0; j < n; j++)
                if (strcmp(klist[i], list[j]) == 0) { hit = true; break; }
        if (hit && hc_parse_effort(raw, render, rendersz)) return true;
    }
    return false;
}

/* PoP: hc_resolve_reasoning_json @ slermes_constants.py:resolve_reasoning_config */
/* fx = {"cfg": {...}|null, "model": str} → render or "null" */
char *hc_resolve_reasoning_json(const json_t *fx) {
    const json_t *cfg = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "cfg") : NULL;
    const json_t *mv = fx ? json_obj_get(fx, "model") : NULL;
    char modelbuf[700];
    const char *model = (mv && mv->type == JSON_STRING && mv->str_val) ? mv->str_val : "";
    snprintf(modelbuf, sizeof(modelbuf), "%s", model);
    const json_t *agent_cfg = NULL;
    const json_t *overrides = NULL;
    if (cfg && cfg->type == JSON_OBJECT) {
        const json_t *ac = json_obj_get(cfg, "agent");
        if (ac && ac->type == JSON_OBJECT) {
            agent_cfg = ac;
            const json_t *ro = json_obj_get(ac, "reasoning_overrides");
            /* (agent_cfg.get("reasoning_overrides") or {}) */
            bool falsy = !ro || ro->type == JSON_NULL ||
                         (ro->type == JSON_BOOL && !ro->bool_val) ||
                         (ro->type == JSON_NUMBER && ro->num_val == 0.0) ||
                         (ro->type == JSON_STRING && !(ro->str_val && ro->str_val[0])) ||
                         ((ro->type == JSON_ARRAY || ro->type == JSON_OBJECT) && ro->c.count == 0);
            if (!falsy) overrides = ro;
        }
        if (!modelbuf[0]) {
            const json_t *mcfg = json_obj_get(cfg, "model");
            const char *mc = "";
            char mcbuf[700];
            mcbuf[0] = '\0';
            if (mcfg && mcfg->type == JSON_OBJECT) {
                const json_t *dv = json_obj_get(mcfg, "default");
                if (dv && dv->type == JSON_STRING && dv->str_val && dv->str_val[0]) mc = dv->str_val;
                else {
                    const json_t *mv2 = json_obj_get(mcfg, "model");
                    if (mv2 && mv2->type == JSON_STRING && mv2->str_val) mc = mv2->str_val;
                }
                snprintf(mcbuf, sizeof(mcbuf), "%s", mc);
                mc = mcbuf;
            } else if (mcfg && mcfg->type == JSON_STRING && mcfg->str_val) {
                mc = mcfg->str_val;
            }
            /* model = model_cfg.strip() if str else "" */
            const char *q = mc;
            while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
            size_t len = strlen(q);
            while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' ||
                                q[len-1] == '\n' || q[len-1] == '\r')) len--;
            char stripped[700];
            if (len >= sizeof(stripped)) len = sizeof(stripped) - 1;
            memcpy(stripped, q, len);
            stripped[len] = '\0';
            snprintf(modelbuf, sizeof(modelbuf), "%s", stripped);
        }
    }
    char render[400];
    render[0] = '\0';
    if (hc_per_model(modelbuf, overrides, render, sizeof(render)))
        return strdup(render);
    const json_t *effort = agent_cfg ? json_obj_get(agent_cfg, "reasoning_effort") : NULL;
    /* agent_cfg.get("reasoning_effort", "") — missing → "" */
    static const json_t EMPTY_STR = {0};
    (void)EMPTY_STR;
    if (!effort) {
        json_t *tmp = json_string("");
        bool ok = hc_parse_effort(tmp, render, sizeof(render));
        json_free(tmp);
        return strdup(ok ? render : "null");
    }
    if (hc_parse_effort(effort, render, sizeof(render)))
        return strdup(render);
    return strdup("null");
}
