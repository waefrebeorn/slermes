/*
 * mcp_tool_errors.c — C home for upstream Slermes tools/mcp_tool_errors.py.
 *
 * PoP: w8_mcptoolerr_c679c5_resolve_identity_header @ tools/mcp_tool_errors.py:_resolve_identity_header
 * PoP: w8_mcptoolerr_c679c5_apply_identity_header @ tools/mcp_tool_errors.py:_apply_identity_header
 * PoP: w8_mcptoolerr_c679c5_validate_remote_mcp_url @ tools/mcp_tool_errors.py:_validate_remote_mcp_url
 * PoP: w8_mcptoolerr_c679c5_shown_url @ tools/mcp_tool_errors.py:_shown_url
 */
#include "noc_w8_mcptoolerr_c679c5.h"
#include "slermes_json.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int is_ws(unsigned char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f';
}
static char *strip_ws(const char *s) {
    if (!s) return NULL;
    const unsigned char *a = (const unsigned char *)s;
    while (*a && is_ws(*a)) a++;
    const unsigned char *b = a + strlen((const char *)a);
    while (b > a && is_ws(b[-1])) b--;
    size_t n = (size_t)(b - a);
    char *out = (char *)malloc(n + 1);
    if (out) { memcpy(out, a, n); out[n] = '\0'; }
    return out;
}
static char *lower_copy(const char *s) {
    if (!s) return NULL;
    char *out = (char *)malloc(strlen(s) + 1);
    if (out) { size_t i; for (i = 0; s[i]; ++i) out[i] = (char)tolower((unsigned char)s[i]); out[i] = '\0'; }
    return out;
}

/* Resolve the static identity_header into [name, value]; NULL when invalid. */
static struct json_t *resolve_static(const struct json_t *config) {
    if (!config || config->type != JSON_OBJECT) return NULL;
    const struct json_t *raw = json_obj_get(config, "identity_header");
    if (!raw || raw->type != JSON_OBJECT) return NULL;
    const struct json_t *nv = json_obj_get(raw, "name");
    if (!nv || nv->type != JSON_STRING) return NULL;
    char *nm = strip_ws(nv->str_val);
    if (!nm || !*nm) { free(nm); return NULL; }
    const struct json_t *vf = json_obj_get(raw, "value_from");
    const char *vfs = (vf && vf->type == JSON_STRING) ? vf->str_val : "static";
    char *vfl = lower_copy(strip_ws(vfs));
    int ok = vfl && !strcmp(vfl, "static");
    free(vfl);
    if (!ok) { free(nm); return NULL; }
    const struct json_t *vv = json_obj_get(raw, "value");
    if (!vv || vv->type != JSON_STRING) { free(nm); return NULL; }
    char *vt = strip_ws(vv->str_val);
    if (!vt || !*vt) { free(nm); free(vt); return NULL; }
    free(vt);
    struct json_t *arr = json_array();
    json_append(arr, json_string(nm));   /* name.strip() */
    json_append(arr, json_string(vv->str_val));  /* value verbatim */
    free(nm);
    return arr;
}

struct json_t *w8_mcptoolerr_c679c5_resolve_identity_header(const char *server_name,
        const struct json_t *config) {
    (void)server_name;  /* only used in warning text */
    return resolve_static(config);
}

struct json_t *w8_mcptoolerr_c679c5_apply_identity_header(const char *server_name,
        const struct json_t *config, const struct json_t *headers) {
    (void)server_name;
    struct json_t *out = headers && headers->type == JSON_OBJECT ? json_copy(headers) : json_object();
    struct json_t *resolved = resolve_static(config);
    if (!resolved) return out;
    const char *name = json_get(resolved, 0)->str_val;
    const char *value = json_get(resolved, 1)->str_val;
    char *nl = lower_copy(name);
    int present = 0;
    for (size_t i = 0; i < json_object_size(out); ++i) {
        const char *k = json_object_get_key_at(out, i);
        char *kl = lower_copy(k ? k : "");
        if (kl && nl && !strcmp(kl, nl)) { present = 1; free(kl); break; }
        free(kl);
    }
    if (!present) json_set(out, name, json_string(value));
    free(nl);
    json_free(resolved);
    return out;
}

static const char *py_type_name(const struct json_t *v) {
    if (!v) return "NoneType";
    switch (v->type) {
        case JSON_NULL: return "NoneType";
        case JSON_BOOL: return "bool";
        case JSON_NUMBER:
            return v->num_val == (double)(long long)v->num_val ? "int" : "float";
        case JSON_STRING: return "str";
        case JSON_ARRAY: return "list";
        case JSON_OBJECT: return "dict";
    }
    return "object";
}

static char *err_msg(const char *server_name, const char *detail) {
    char *m = (char *)malloc(strlen(server_name) + strlen(detail) + 64);
    if (m) sprintf(m, "Invalid MCP URL for '%s': %s", server_name, detail);
    return m;
}

struct json_t *w8_mcptoolerr_c679c5_validate_remote_mcp_url(const char *server_name,
        const struct json_t *url) {
    struct json_t *res = json_object();
    if (!url || url->type != JSON_STRING) {
        char d[128];
        sprintf(d, "expected a string, got %s", py_type_name(url));
        char *m = err_msg(server_name, d);
        json_set(res, "error", json_string(m ? m : d)); free(m); return res;
    }
    char *stripped = strip_ws(url->str_val);
    if (!stripped || !*stripped) {
        char *m = err_msg(server_name, "empty url");
        json_set(res, "error", json_string(m)); free(m); free(stripped); return res;
    }
    /* urlparse: scheme is [A-Za-z][A-Za-z0-9+.-]* before ':' */
    char scheme[64] = {0};
    const char *colon = strchr(stripped, ':');
    int scheme_ok = 0;
    if (colon) {
        size_t n = (size_t)(colon - stripped);
        if (n && n < sizeof(scheme) && isalpha((unsigned char)stripped[0])) {
            int all = 1;
            for (size_t i = 0; i < n; ++i) {
                unsigned char c = (unsigned char)stripped[i];
                if (!(isalnum(c) || c == '+' || c == '-' || c == '.')) { all = 0; break; }
            }
            if (all) { memcpy(scheme, stripped, n); scheme[n] = '\0'; scheme_ok = 1; }
        }
    }
    char *sl = lower_copy(scheme_ok ? scheme : "");
    if (!sl || (strcmp(sl, "http") && strcmp(sl, "https"))) {
        char d[512];
        sprintf(d, "scheme must be http or https, got '%s' ('%s')", scheme_ok ? scheme : "", stripped);
        char *m = err_msg(server_name, d);
        json_set(res, "error", json_string(m ? m : d)); free(m); free(sl); free(stripped); return res;
    }
    free(sl);
    /* netloc: after '://' up to first '/', '?' or '#' */
    const char *after = colon + 1;
    const char *net = NULL;
    size_t netlen = 0;
    if (*after == '/' && *(after + 1) == '/') {
        net = after + 2;
        const char *q = net;
        while (*q && *q != '/' && *q != '?' && *q != '#') q++;
        netlen = (size_t)(q - net);
    }
    if (!net || netlen == 0) {
        char d[512]; sprintf(d, "missing host ('%s')", stripped);
        char *m = err_msg(server_name, d);
        json_set(res, "error", json_string(m)); free(m); free(stripped); return res;
    }
    /* hostname: netloc after optional userinfo, strip port; empty for ":8080" */
    const char *host = net;
    const char *at = memchr(net, '@', netlen);
    if (at) { host = at + 1; netlen -= (size_t)(at + 1 - net); }
    int host_empty = 1;
    if (netlen && *host != ':') host_empty = 0;
    if (host_empty) {
        char d[512]; sprintf(d, "missing hostname ('%s')", stripped);
        char *m = err_msg(server_name, d);
        json_set(res, "error", json_string(m)); free(m); free(stripped); return res;
    }
    json_set(res, "ok", json_string(stripped));
    free(stripped);
    return res;
}

static int sensitive_param(const char *name) {
    if (!name || !*name) return 0;
    static const char *const names[] = {
        "access_token","api_key","apikey","auth","client_secret","code","id_token",
        "jwt","key","password","refresh_token","secret","session","sig","signature",
        "token","usertoken","x_amz_signature","x_google_signature"
    };
    char *c = lower_copy(name);
    for (size_t i = 0; c && i < sizeof(names) / sizeof(names[0]); ++i)
        if (!strcmp(c, names[i])) { free(c); return 1; }
    if (c) {
        /* Affixed names: pageToken, x-api-key, ... */
        const char *hits[] = {"token","key","secret","password","passwd","signature","sig","auth","session","jwt"};
        for (size_t i = 0; i < sizeof(hits) / sizeof(hits[0]); ++i)
            if (strstr(c, hits[i])) { free(c); return 1; }
    }
    free(c);
    return 0;
}

char *w8_mcptoolerr_c679c5_shown_url(const char *url) {
    if (!url) return NULL;
    /* Build result incrementally into a buffer. */
    size_t cap = strlen(url) * 4 + 64;
    char *out = (char *)malloc(cap);
    if (!out) return NULL;
    size_t o = 0;
    const char *p = url;
    const char *scheme = strstr(url, "://");
    int did_userinfo = 0;
    while (*p) {
        /* userinfo: scheme://...@ -> scheme://***:***@ (before first '/' after authority). */
        if (!did_userinfo && scheme && p == scheme + 3) {
            const char *at = strchr(p, '@');
            const char *slash = strchr(p, '/');
            const char *q = url;
            if (at && (!slash || at < slash)) {
                o += (size_t)sprintf(out + o, "***:***@");
                p = at + 1;
                did_userinfo = 1;
                (void)q;
                continue;
            }
            did_userinfo = 1;
        }
        /* query param: [?&]name=value -> mask value when name is sensitive. */
        if (*p == '?' || *p == '&') {
            char sep = *p;
            const char *ns = p + 1;
            const char *eq = strchr(ns, '=');
            const char *end = eq ? eq + 1 : ns;
            const char *stop = end;
            while (*stop && *stop != '&' && *stop != '#') stop++;
            if (eq) {
                size_t nlen = (size_t)(eq - ns);
                char *nm = (char *)malloc(nlen + 1);
                if (nm) {
                    memcpy(nm, ns, nlen); nm[nlen] = '\0';
                    if (sensitive_param(nm)) {
                        out[o++] = sep;
                        o += (size_t)sprintf(out + o, "%s=***", nm);
                        p = stop;
                        free(nm);
                        continue;
                    }
                    free(nm);
                }
            }
        }
        out[o++] = *p++;
    }
    out[o] = '\0';
    return out;
}

/* ---- batch90: MCP session-expired classification ---- */

/* PoP: me90_is_session_expired_json @ tools/mcp/errors.py:_is_session_expired_error
 * fx = {nodes:[{msg:str, code:any, has_error:bool, transport:bool, interrupted:bool}],
 *       transport_on:bool}
 * (nodes are the _iter_exception_nodes seam; transport isinstance via the
 *  _optional_types seam, represented by transport_on + node.transport) */
char *me90_is_session_expired_json(const json_t *fx) {
    static const char *const markers[] = {
        "invalid or expired session", "expired session", "session expired",
        "session not found", "unknown session", "session terminated",
        "closedresourceerror", "closed resource", "transport is closed",
        "connection closed", "broken pipe", "end of file", NULL};
    const json_t *tv = json_obj_get(fx, "transport_on");
    int transport_on = tv && tv->type == JSON_BOOL && tv->bool_val;
    const json_t *nodes = json_obj_get(fx, "nodes");
    int found = 0;
    if (nodes && nodes->type == JSON_ARRAY) {
        for (size_t i = 0; i < nodes->c.count; i++) {
            const json_t *node = nodes->c.items[i];
            if (!node || node->type != JSON_OBJECT) continue;
            const json_t *iv = json_obj_get(node, "interrupted");
            if (iv && iv->type == JSON_BOOL && iv->bool_val) return strdup("False");
            const json_t *mv = json_obj_get(node, "msg");
            const char *msg = (mv && mv->type == JSON_STRING && mv->str_val) ? mv->str_val : "";
            char lower[4096];
            size_t ml = strlen(msg);
            if (ml >= sizeof lower) ml = sizeof lower - 1;
            for (size_t k = 0; k < ml; k++) {
                char c = msg[k];
                if (c >= 'A' && c <= 'Z') c = (char)(c + 32);
                lower[k] = c;
            }
            lower[ml] = 0;
            int hit = 0;
            const json_t *hv = json_obj_get(node, "has_error");
            const json_t *cv = json_obj_get(node, "code");
            if (hv && hv->type == JSON_BOOL && hv->bool_val &&
                cv && cv->type == JSON_NUMBER && cv->num_val == 404) {
                hit = 1;
            }
            const json_t *trv = json_obj_get(node, "transport");
            if (!hit && transport_on && trv && trv->type == JSON_BOOL && trv->bool_val) hit = 1;
            if (!hit) {
                for (int m = 0; markers[m]; m++) {
                    if (strstr(lower, markers[m])) { hit = 1; break; }
                }
            }
            if (hit) found = 1;
        }
    }
    return strdup(found ? "True" : "False");
}

/* ---- batch91: mcp env/exc/classify helpers ---- */

static int mc91_is_ws(unsigned char c) {
    return c == ' ' || c == 9 || c == 10 || c == 13 || c == 11 || c == 12;
}

static char *mc91_strip_dup(const char *s) {
    while (*s && mc91_is_ws((unsigned char)*s)) s++;
    size_t len = strlen(s);
    while (len > 0 && mc91_is_ws((unsigned char)s[len - 1])) len--;
    char *out = (char *)malloc(len + 1);
    if (!out) return strdup("");
    memcpy(out, s, len);
    out[len] = 0;
    return out;
}

static void mc91_py_str(char *out, size_t cap, const json_t *v) {
    out[0] = 0;
    if (!v || v->type == JSON_NULL) { snprintf(out, cap, "None"); return; }
    if (v->type == JSON_STRING) { snprintf(out, cap, "%s", v->str_val ? v->str_val : ""); return; }
    if (v->type == JSON_BOOL) { snprintf(out, cap, "%s", v->bool_val ? "True" : "False"); return; }
    if (v->type == JSON_NUMBER) {
        double d = v->num_val;
        long long iv = (long long)d;
        if ((double)iv == d && d > -1.0e16 && d < 1.0e16) snprintf(out, cap, "%lld", iv);
        else snprintf(out, cap, "%.17g", d);
        return;
    }
    snprintf(out, cap, "None");
}

/* PoP: mc91_env_ref_name_json @ tools/mcp/models.py:_env_ref_name; fx = {ref:str} */
char *mc91_env_ref_name_json(const json_t *fx) {
    const json_t *rv = json_obj_get(fx, "ref");
    if (!rv || rv->type != JSON_STRING || !rv->str_val) return strdup("ERROR:AttributeError");
    char *s1 = mc91_strip_dup(rv->str_val);
    if (strncmp(s1, "env:", 4) == 0) {
        char *s2 = mc91_strip_dup(s1 + 4);
        free(s1);
        return s2;
    }
    return s1;
}

/* PoP: mc91_exc_str_json @ tools/mcp/models.py:_exc_str
 * fx = {msg:str, repr_str:str} (str(exc) / repr(exc) seams) */
char *mc91_exc_str_json(const json_t *fx) {
    const json_t *mv = json_obj_get(fx, "msg");
    const char *msg = (mv && mv->type == JSON_STRING && mv->str_val) ? mv->str_val : "";
    char *stripped = mc91_strip_dup(msg);
    if (stripped[0]) return stripped;
    free(stripped);
    const json_t *rv = json_obj_get(fx, "repr_str");
    return strdup((rv && rv->type == JSON_STRING && rv->str_val) ? rv->str_val : "");
}

/* PoP: mc91_classify_failure_json @ tools/mcp/errors.py:_classify_mcp_failure
 * fx = {is_auth:bool, named:bool, fnf:bool, is_oserror:bool, errno_num:number|null,
 *       status_code:number|null} (root/unwrapped + isinstance seams as flags) */
char *mc91_classify_failure_json(const json_t *fx) {
    int perm = 0;
    const json_t *av = json_obj_get(fx, "is_auth");
    if (av && av->type == JSON_BOOL && av->bool_val) perm = 1;
    const json_t *nv = json_obj_get(fx, "named");
    if (nv && nv->type == JSON_BOOL && nv->bool_val) perm = 1;
    const json_t *fv = json_obj_get(fx, "fnf");
    if (fv && fv->type == JSON_BOOL && fv->bool_val) perm = 1;
    const json_t *ov = json_obj_get(fx, "is_oserror");
    const json_t *ev = json_obj_get(fx, "errno_num");
    if (ov && ov->type == JSON_BOOL && ov->bool_val &&
        ev && ev->type == JSON_NUMBER && ev->num_val == 2) perm = 1;
    const json_t *sv = json_obj_get(fx, "status_code");
    if (sv && sv->type == JSON_NUMBER && (sv->num_val == 401 || sv->num_val == 403)) perm = 1;
    return strdup(perm ? "permanent" : "transient");
}

static int mc91_keycmp(const void *a, const void *b) {
    const char * const *ka = (const char * const *)a;
    const char * const *kb = (const char * const *)b;
    return strcmp(*ka, *kb);
}

static void mc91_escape(char *out, size_t cap, size_t *pos, const char *s) {
    size_t p = *pos;
    if (p + 1 < cap) out[p++] = '"';
    for (size_t i = 0; s && s[i]; i++) {
        unsigned char c = (unsigned char)s[i];
        char tmp[8];
        const char *rep = NULL;
        char one[2];
        one[0] = (char)c; one[1] = 0;
        if (c == '"') rep = "\\\"";
        else if (c == 92) rep = "\\\\";
        else if (c == 10) rep = "\\n";
        else if (c == 13) rep = "\\r";
        else if (c == 9) rep = "\\t";
        else if (c < 0x20) { snprintf(tmp, sizeof tmp, "\\u%04x", c); rep = tmp; }
        else rep = one;
        size_t rl = strlen(rep);
        if (p + rl + 2 < cap) { memcpy(out + p, rep, rl); p += rl; }
    }
    if (p + 1 < cap) out[p++] = '"';
    out[p] = 0;
    *pos = p;
}

/* PoP: mc91_build_safe_env_json @ tools/mcp/transport.py:_build_safe_env
 * fx = {environ:{}, source_names:[], withheld:[], secrets:{}, slermes_home:str,
 *       user_env:{k:{value:str, unset:bool}}|null} -> sorted json object */
char *mc91_build_safe_env_json(const json_t *fx) {
    static const char *const safe_keys[] = {
        "PATH", "HOME", "USER", "LANG", "LC_ALL", "TERM", "SHELL", "TMPDIR", NULL};
    static const char *const safe_ci[] = {
        "ALLUSERSPROFILE", "APPDATA", "COMMONPROGRAMFILES", "COMMONPROGRAMFILES(X86)",
        "COMMONPROGRAMW6432", "COMPUTERNAME", "COMSPEC", "HOMEDRIVE", "HOMEPATH",
        "LOCALAPPDATA", "NUMBER_OF_PROCESSORS", "OS", "PATHEXT", "PROCESSOR_ARCHITECTURE",
        "PROGRAMDATA", "PROGRAMFILES", "PROGRAMFILES(X86)", "PROGRAMW6432", "PUBLIC",
        "SYSTEMDRIVE", "SYSTEMROOT", "TEMP", "TMP", "USERDOMAIN", "USERNAME",
        "USERPROFILE", "WINDIR", NULL};
    json_t *env = json_object();
    const json_t *environ_obj = json_obj_get(fx, "environ");
    if (environ_obj && environ_obj->type == JSON_OBJECT) {
        for (size_t i = 0; i < environ_obj->c.count; i++) {
            const char *key = environ_obj->c.keys[i];
            const json_t *val = environ_obj->c.items[i];
            int keep = 0;
            for (int k = 0; safe_keys[k] && !keep; k++) if (strcmp(key, safe_keys[k]) == 0) keep = 1;
            if (!keep) {
                char up[256];
                size_t kl = strlen(key);
                if (kl >= sizeof up) kl = sizeof up - 1;
                for (size_t j = 0; j < kl; j++) {
                    char c = key[j];
                    if (c >= 'a' && c <= 'z') c = (char)(c - 32);
                    up[j] = c;
                }
                up[kl] = 0;
                for (int k = 0; safe_ci[k] && !keep; k++) if (strcmp(up, safe_ci[k]) == 0) keep = 1;
            }
            if (!keep && strncmp(key, "XDG_", 4) == 0) keep = 1;
            if (keep) json_set(env, key, json_copy(val));
        }
    }
    const json_t *secret_names = json_obj_get(fx, "source_names");
    const json_t *withheld = json_obj_get(fx, "withheld");
    const json_t *secrets = json_obj_get(fx, "secrets");
    if (secret_names && secret_names->type == JSON_ARRAY) {
        for (size_t i = 0; i < secret_names->c.count; i++) {
            const json_t *nv = secret_names->c.items[i];
            if (!nv || nv->type != JSON_STRING || !nv->str_val) continue;
            const char *key = nv->str_val;
            int skip = 0;
            if (withheld && withheld->type == JSON_ARRAY) {
                for (size_t w = 0; w < withheld->c.count; w++) {
                    const json_t *wv = withheld->c.items[w];
                    if (wv && wv->type == JSON_STRING && wv->str_val && strcmp(wv->str_val, key) == 0) skip = 1;
                }
            }
            if (skip) continue;
            const json_t *sv = secrets ? json_obj_get(secrets, key) : NULL;
            if (sv && sv->type != JSON_NULL) json_set(env, key, json_copy(sv));
        }
    }
    static const char *const kanban_keys[] = {"SLERMES_KANBAN_DB", "SLERMES_KANBAN_BOARD", NULL};
    for (int i = 0; kanban_keys[i]; i++) {
        const json_t *v = environ_obj ? json_obj_get(environ_obj, kanban_keys[i]) : NULL;
        if (v) json_set(env, kanban_keys[i], json_copy(v));
    }
    const json_t *hh = json_obj_get(fx, "slermes_home");
    json_set(env, "SLERMES_HOME", json_string((hh && hh->type == JSON_STRING && hh->str_val) ? hh->str_val : ""));
    const json_t *user_env = json_obj_get(fx, "user_env");
    if (user_env && user_env->type == JSON_OBJECT && user_env->c.count > 0) {
        for (size_t i = 0; i < user_env->c.count; i++) {
            const json_t *entry = user_env->c.items[i];
            int unset = 0;
            const json_t *val = entry;
            if (entry && entry->type == JSON_OBJECT) {
                const json_t *uv = json_obj_get(entry, "unset");
                unset = uv && uv->type == JSON_BOOL && uv->bool_val;
                val = json_obj_get(entry, "value");
            }
            if (!unset) json_set(env, user_env->c.keys[i], json_copy(val));
        }
    }
    char *out = (char *)malloc(16384);
    if (!out) return strdup("{}");
    size_t pos = 0;
    out[pos++] = '{';
    const char **keys = (const char **)calloc(env->c.count ? env->c.count : 1, sizeof(char *));
    size_t nk = 0;
    if (keys) {
        for (size_t i = 0; i < env->c.count; i++) {
            int dup = 0;
            for (size_t k = 0; k < nk; k++) if (strcmp(keys[k], env->c.keys[i]) == 0) { dup = 1; break; }
            if (!dup) keys[nk++] = env->c.keys[i];
        }
        qsort(keys, nk, sizeof(char *), mc91_keycmp);
    }
    for (size_t k = 0; k < nk; k++) {
        if (k) { out[pos++] = ','; out[pos++] = ' '; }
        mc91_escape(out, 16384, &pos, keys[k]);
        if (pos + 2 < 16384) { out[pos++] = ':'; out[pos++] = ' '; }
        const json_t *v = json_obj_get(env, keys[k]);
        char nb[2048];
        mc91_py_str(nb, sizeof nb, v);
        if (v && v->type == JSON_STRING && v->str_val) {
            mc91_escape(out, 16384, &pos, v->str_val);
        } else {
            mc91_escape(out, 16384, &pos, nb);
        }
    }
    if (pos + 1 < 16384) out[pos++] = '}';
    out[pos] = 0;
    free(keys);
    json_free(env);
    return out;
}
