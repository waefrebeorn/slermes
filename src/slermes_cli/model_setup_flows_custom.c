/*
 * model_setup_flows_custom.c — C home for upstream Slermes slermes_cli/model_setup_flows_custom.py.
 * STATUS: C HOME CREATED — behavior port PENDING. This file is provenance,
 *          not verified parity. It is deliberately not linked into the build.
 * PoP: slermes_cli_model_setup_flows_custom_pending @ slermes_cli/model_setup_flows_custom.py:<module>
 */
#include <stddef.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "slermes_json.h"

void slermes_cli_model_setup_flows_custom_port_pending(void) { (void)0; }

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "slermes_json.h"

static void msf_cu_normalize_route(const char *raw, char *out, size_t out_cap) {
    snprintf(out, out_cap, "%s", raw ? raw : "");
    if (!raw || !*raw) return;
    for (const char *p = raw; *p; p++) if ((unsigned char)*p <= 0x20) return;
    const char *scheme_end = strstr(raw, "://");
    if (!scheme_end || scheme_end == raw) return;
    size_t scheme_len = (size_t)(scheme_end - raw);
    if (scheme_len >= 32) return;
    char scheme[32];
    for (size_t i = 0; i < scheme_len; i++) scheme[i] = (char)tolower((unsigned char)raw[i]);
    scheme[scheme_len] = '\0';
    const char *auth = scheme_end + 3;
    const char *auth_end = auth;
    while (*auth_end && *auth_end != '/' && *auth_end != '?' && *auth_end != '#') auth_end++;
    if (auth_end == auth) return;
    const char *at = NULL;
    for (const char *p = auth; p < auth_end; p++) if (*p == '@') at = p;
    const char *hostport = at ? at + 1 : auth;
    if (hostport >= auth_end) return;
    char hostname[256];
    long port = -1;
    int bracketed = (*hostport == '[');
    const char *host_end = auth_end;
    if (bracketed) {
        const char *cb = memchr(hostport, ']', (size_t)(auth_end - hostport));
        if (!cb) return;
        size_t hl = (size_t)(cb - (hostport + 1));
        if (hl >= sizeof(hostname)) return;
        memcpy(hostname, hostport + 1, hl); hostname[hl] = '\0';
        host_end = cb + 1;
        if (host_end < auth_end) {
            if (*host_end != ':') return;
            host_end++;
            if (host_end < auth_end) {
                port = 0;
                for (const char *p = host_end; p < auth_end; p++) {
                    if (!isdigit((unsigned char)*p)) return;
                    port = port * 10 + (*p - '0');
                    if (port > 65535) return;
                }
            }
        }
    } else {
        const char *colon = NULL;
        for (const char *p = hostport; p < auth_end; p++) if (*p == ':') { colon = p; break; }
        const char *hend = colon ? colon : auth_end;
        size_t hl = (size_t)(hend - hostport);
        if (hl == 0 || hl >= sizeof(hostname)) return;
        memcpy(hostname, hostport, hl); hostname[hl] = '\0';
        if (colon && colon + 1 < auth_end) {
            port = 0;
            for (const char *p = colon + 1; p < auth_end; p++) {
                if (!isdigit((unsigned char)*p)) return;
                port = port * 10 + (*p - '0');
                if (port > 65535) return;
            }
        }
    }
    if (!*hostname) return;
    {
        char *pct = strchr(hostname, '%');
        size_t zone_at = pct ? (size_t)(pct - hostname) : strlen(hostname);
        for (size_t i = 0; i < zone_at; i++) hostname[i] = (char)tolower((unsigned char)hostname[i]);
    }
    int had_query = 0;
    {
        const char *hash = strchr(raw, '#');
        const char *lim = hash ? hash : raw + strlen(raw);
        for (const char *p = raw; p < lim; p++) if (*p == '?') { had_query = 1; break; }
    }
    const char *path_start = auth_end;
    const char *path_end = path_start;
    while (*path_end && *path_end != '?' && *path_end != '#') path_end++;
    size_t path_len = (size_t)(path_end - path_start);
    if (!had_query && path_len > 0 && path_start[path_len - 1] == '/') path_len--;
    const char *query = NULL;
    size_t query_len = 0;
    if (*path_end == '?') {
        query = path_end + 1;
        const char *qe = query;
        while (*qe && *qe != '#') qe++;
        query_len = (size_t)(qe - query);
    }
    int wrap_bracket = bracketed || strchr(hostname, ':') != NULL;
    int default_port = (port == 80 && strcmp(scheme, "http") == 0) ||
                       (port == 443 && strcmp(scheme, "https") == 0);
    char hostbuf[320];
    if (at) {
        size_t ulen = (size_t)(at - auth);
        if (wrap_bracket) snprintf(hostbuf, sizeof(hostbuf), "%.*s@[%s]", (int)ulen, auth, hostname);
        else snprintf(hostbuf, sizeof(hostbuf), "%.*s@%s", (int)ulen, auth, hostname);
    } else {
        if (wrap_bracket) snprintf(hostbuf, sizeof(hostbuf), "[%s]", hostname);
        else snprintf(hostbuf, sizeof(hostbuf), "%s", hostname);
    }
    if (port >= 0 && !default_port) {
        size_t used = strlen(hostbuf);
        snprintf(hostbuf + used, sizeof(hostbuf) - used, ":%ld", port);
    }
    char *dst = out;
    size_t cap = out_cap;
    int n1 = snprintf(dst, cap, "%s://%s%.*s", scheme, hostbuf, (int)path_len, path_start);
    if (n1 < 0) return;
    dst += n1 < (int)cap ? n1 : (int)cap - 1;
    cap -= (size_t)(dst - out);
    if (query_len > 0) {
        int n2 = snprintf(dst, cap, "?%.*s", (int)query_len, query);
        if (n2 > 0) dst += n2 < (int)cap ? n2 : (int)cap - 1;
    } else if (had_query) {
        int n2 = snprintf(dst, cap, "?");
        if (n2 > 0) dst += n2;
    }
    *dst = '\0';
}


static char *msf_cu_trimdup(const char *s) {
    if (!s) return strdup("");
    while (*s && isspace((unsigned char)*s)) s++;
    size_t n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1])) n--;
    return strndup(s, n);
}

static const char *msf_cu_fx_str(const json_t *fx, const char *key) {
    const json_t *v = fx ? json_obj_get(fx, key) : NULL;
    return (v && v->type == JSON_STRING) ? v->str_val : NULL;
}

static int msf_cu_fx_bool(const json_t *fx, const char *key, int def) {
    const json_t *v = fx ? json_obj_get(fx, key) : NULL;
    if (!v || v->type == JSON_NULL) return def;
    if (v->type == JSON_BOOL) return v->bool_val ? 1 : 0;
    if (v->type == JSON_NUMBER) return v->num_val != 0;
    if (v->type == JSON_STRING) return v->str_val && *v->str_val;
    return 1;
}

static int msf_cu_origin_parse(const char *url, char *scheme, size_t scap, char *host, size_t hcap, long *port_out) {
    scheme[0] = '\0'; host[0] = '\0'; *port_out = 0;
    if (!url || !*url) return 0;
    const char *sep = strstr(url, "://");
    if (!sep) return 0;
    size_t sl = (size_t)(sep - url);
    if (sl >= scap) sl = scap - 1;
    for (size_t i = 0; i < sl; i++) scheme[i] = (char)tolower((unsigned char)url[i]);
    scheme[sl] = '\0';
    const char *auth = sep + 3;
    const char *auth_end = auth;
    while (*auth_end && *auth_end != '/' && *auth_end != '?' && *auth_end != '#') auth_end++;
    const char *at = NULL;
    for (const char *p = auth; p < auth_end; p++) if (*p == '@') at = p;
    const char *hp = at ? at + 1 : auth;
    long port = -1;
    const char *hend = auth_end;
    if (hp < hend && *hp == '[') {
        const char *cb = memchr(hp, ']', (size_t)(hend - hp));
        if (!cb) return 0;
        size_t hl = (size_t)(cb - (hp + 1));
        if (hl >= hcap) hl = hcap - 1;
        for (size_t i = 0; i < hl; i++) host[i] = (char)tolower((unsigned char)hp[1 + i]);
        host[hl] = '\0';
        hend = cb + 1;
        if (hend < auth_end) {
            if (*hend != ':') return 0;
            hend++;
            if (hend < auth_end) {
                port = 0;
                for (const char *p = hend; p < auth_end; p++) {
                    if (!isdigit((unsigned char)*p)) return 0;
                    port = port * 10 + (*p - '0');
                    if (port > 65535) return 0;
                }
            }
        }
    } else {
        const char *colon = NULL;
        for (const char *p = hp; p < auth_end; p++) if (*p == ':') { colon = p; break; }
        const char *he = colon ? colon : auth_end;
        size_t hl = (size_t)(he - hp);
        if (hl == 0 || hl >= hcap) return 0;
        for (size_t i = 0; i < hl; i++) host[i] = (char)tolower((unsigned char)hp[i]);
        host[hl] = '\0';
        if (colon && colon + 1 < auth_end) {
            port = 0;
            for (const char *p = colon + 1; p < auth_end; p++) {
                if (!isdigit((unsigned char)*p)) return 0;
                port = port * 10 + (*p - '0');
                if (port > 65535) return 0;
            }
        }
    }
    if (!*host) return 0;
    if (port < 0) {
        if (strcmp(scheme, "https") == 0) port = 443;
        else if (strcmp(scheme, "http") == 0) port = 80;
        else port = 0;
    }
    *port_out = port;
    return 1;
}

static int msf_cu_same_origin(const char *a, const char *b) {
    char sa[64], ha[256], sb[64], hb[256];
    long pa = 0, pb = 0;
    if (!msf_cu_origin_parse(a, sa, sizeof(sa), ha, sizeof(ha), &pa)) return 0;
    if (!msf_cu_origin_parse(b, sb, sizeof(sb), hb, sizeof(hb), &pb)) return 0;
    return strcmp(sa, sb) == 0 && strcmp(ha, hb) == 0 && pa == pb;
}

static void msf_cu_ev_push(json_t *events, json_t *ev) { json_append(events, ev); }

static void msf_cu_ev_str(json_t *events, const char *tag, const char *v) {
    json_t *ev = json_array();
    json_append(ev, json_string(tag));
    if (v) json_append(ev, json_string(v)); else json_append(ev, json_null());
    msf_cu_ev_push(events, ev);
}

static char *msf_cu_render_events(json_t *events, json_t *config_model_owned) {
    json_t *root = json_object();
    json_set(root, "events", events);
    if (config_model_owned) json_set(root, "config_model", config_model_owned);
    char *ser = json_serialize(root);
    json_free(root);
    return ser;
}

static json_t *msf_cu_load_model_section(const json_t *load_cfg, json_t **cfg_out) {
    json_t *cfg = (load_cfg && load_cfg->type == JSON_OBJECT) ? json_copy(load_cfg) : json_object();
    const json_t *mn = json_obj_get(cfg, "model");
    json_t *model = NULL;
    if (mn && mn->type == JSON_OBJECT) model = (json_t *)mn;
    else if (mn && mn->type == JSON_STRING && mn->str_val[0]) {
        model = json_object();
        json_set(model, "default", json_string(mn->str_val));
        json_set(cfg, "model", model);
    } else {
        model = json_object();
        json_set(cfg, "model", model);
    }
    *cfg_out = cfg;
    return model;
}

static void msf_cu_apply_clear(json_t *model, int clear_api_mode) {
    json_obj_del(model, "api_key");
    json_obj_del(model, "api");
    json_obj_del(model, "key_env");
    json_obj_del(model, "api_key_env");
    if (clear_api_mode) json_obj_del(model, "api_mode");
}

static char *msf_cu_auto_name(const char *base_url) {
    char *short_url = strdup(base_url ? base_url : "");
    if (!short_url) return strdup("");
    /* replace https:// then http:// (all occurrences), rstrip "/" */
    for (int pass = 0; pass < 2; pass++) {
        const char *needle = pass == 0 ? "https://" : "http://";
        size_t nl = strlen(needle);
        char *p = short_url;
        while ((p = strstr(p, needle)) != NULL) {
            memmove(p, p + nl, strlen(p + nl) + 1);
        }
    }
    {
        size_t n = strlen(short_url);
        while (n > 0 && short_url[n - 1] == '/') short_url[--n] = '\0';
    }
    char name[512];
    snprintf(name, sizeof(name), "%s", short_url);
    char *slash = strchr(name, '/');
    if (slash) *slash = '\0';
    free(short_url);
    if (strstr(name, "localhost") || strstr(name, "127.0.0.1")) {
        char *out = malloc(strlen(name) + 16);
        sprintf(out, "Local (%s)", name);
        return out;
    }
    {
        char low[512];
        size_t ll = strlen(name);
        if (ll >= sizeof(low)) ll = sizeof(low) - 1;
        for (size_t i = 0; i < ll; i++) low[i] = (char)tolower((unsigned char)name[i]);
        low[ll] = '\0';
        if (strstr(low, "runpod")) {
            char *out = malloc(strlen(name) + 16);
            sprintf(out, "RunPod (%s)", name);
            return out;
        }
    }
    {
        char *out = strdup(name);
        if (out && out[0]) {
            out[0] = (char)toupper((unsigned char)out[0]);
            for (size_t i = 1; out[i]; i++) out[i] = (char)tolower((unsigned char)out[i]);
        }
        return out;
    }
}

static int msf_cu_parse_context_length(const char *text, long *out) {
    if (!text || !*text) return 0;
    char buf[256];
    size_t w = 0;
    for (const char *p = text; *p; p++) {
        if (*p == ',') continue;
        if (*p == 'k' || *p == 'K') {
            if (w + 3 >= sizeof(buf)) return 0;
            buf[w++] = '0'; buf[w++] = '0'; buf[w++] = '0';
            continue;
        }
        if (w + 1 < sizeof(buf)) buf[w++] = *p;
    }
    buf[w] = '\0';
    if (!w) return 0;
    char *endp = NULL;
    /* python int() accepts underscores between digits */
    int valid = 1;
    size_t i = 0;
    if (buf[i] == '+' || buf[i] == '-') i++;
    int any_digit = 0;
    for (; buf[i]; i++) {
        if (buf[i] == '_') continue;
        if (!isdigit((unsigned char)buf[i])) { valid = 0; break; }
        any_digit = 1;
    }
    if (!valid || !any_digit) return 0;
    char clean[256];
    size_t ci = 0;
    for (size_t k = 0; k < w; k++) if (buf[k] != '_') clean[ci++] = buf[k];
    clean[ci] = '\0';
    long v = strtol(clean, &endp, 10);
    if (!endp || *endp != '\0' || v <= 0) return 0;
    *out = v;
    return 1;
}

char *msf_model_flow_custom(const struct json_t *fx) {
    json_t *events = json_array();
    const char *current_url = msf_cu_fx_str(fx, "env_url");
    const char *current_key = msf_cu_fx_str(fx, "env_key");
    if (!current_url) current_url = "";
    if (!current_key) current_key = "";
    const json_node_t *lines = json_obj_get(fx, "lines");
    size_t line_idx = 0;
    const char *line_base_raw = NULL;
    if (lines && lines->type == JSON_ARRAY && json_array_count(lines) > line_idx) {
        const json_node_t *v = json_get(lines, line_idx++);
        if (v && v->type == JSON_STRING) line_base_raw = v->str_val;
    }
    msf_cu_ev_str(events, "line", line_base_raw);
    const json_node_t *masked_vals = json_obj_get(fx, "masked_values");
    size_t masked_idx = 0;
    const char *masked1_raw = NULL;
    if (masked_vals && masked_vals->type == JSON_ARRAY && json_array_count(masked_vals) > masked_idx) {
        const json_node_t *v = json_get(masked_vals, masked_idx++);
        if (v && v->type == JSON_STRING) masked1_raw = v->str_val;
    }
    msf_cu_ev_str(events, "masked", masked1_raw);
    char *base_url_t = msf_cu_trimdup(line_base_raw ? line_base_raw : "");
    char *api_key_t = msf_cu_trimdup(masked1_raw ? masked1_raw : "");
    if (!*base_url_t && !*current_url) { free(base_url_t); free(api_key_t); return msf_cu_render_events(events, NULL); }
    const char *effective_url_owned = NULL;
    char *eff_url_buf = NULL;
    if (*base_url_t) effective_url_owned = base_url_t;
    else effective_url_owned = (char *)current_url;
    if (strncmp(effective_url_owned, "http://", 7) != 0 && strncmp(effective_url_owned, "https://", 8) != 0) {
        free(base_url_t); free(api_key_t); return msf_cu_render_events(events, NULL);
    }
    char *effective_url = strdup(effective_url_owned);
    const char *effective_key = NULL;
    char *owned_key = NULL;
    if (*api_key_t || !*current_key) {
        effective_key = api_key_t;
    } else {
        const char *key_url = *current_url ? current_url : "https://api.openai.com/v1";
        if (msf_cu_same_origin(key_url, effective_url)) {
            effective_key = current_key;
        } else {
            const char *masked2_raw = NULL;
            if (masked_vals && masked_vals->type == JSON_ARRAY && json_array_count(masked_vals) > masked_idx) {
                const json_node_t *v = json_get(masked_vals, masked_idx++);
                if (v && v->type == JSON_STRING) masked2_raw = v->str_val;
            }
            msf_cu_ev_str(events, "masked", masked2_raw);
            if (msf_cu_fx_bool(fx, "masked_eof", 0)) {
                free(effective_url); free(base_url_t); free(api_key_t);
                return msf_cu_render_events(events, NULL);
            }
            owned_key = msf_cu_trimdup(masked2_raw ? masked2_raw : "");
            effective_key = owned_key;
        }
    }
    {
        char *lower = strdup(effective_url);
        for (char *p = lower; *p; p++) *p = (char)tolower((unsigned char)*p);
        size_t ll = strlen(lower);
        while (ll > 0 && lower[ll - 1] == '/') lower[--ll] = '\0';
        int looks_local = strstr(lower, "localhost") || strstr(lower, "127.0.0.1") || strstr(lower, "0.0.0.0") ||
                          strstr(lower, ":11434") || strstr(lower, ":8080") || strstr(lower, ":5000");
        int ends_v1 = ll >= 3 && strcmp(lower + ll - 3, "/v1") == 0;
        free(lower);
        if (looks_local && !ends_v1) {
            const char *askv = msf_cu_fx_str(fx, "ask_add_v1");
            const char *returned = askv ? askv : "n";
            msf_cu_ev_str(events, "ask", returned);
            char low2[64];
            size_t rl = strlen(returned);
            if (rl >= sizeof(low2)) rl = sizeof(low2) - 1;
            for (size_t i = 0; i < rl; i++) low2[i] = (char)tolower((unsigned char)returned[i]);
            low2[rl] = '\0';
            if (strcmp(low2, "") == 0 || strcmp(low2, "y") == 0 || strcmp(low2, "yes") == 0) {
                char *nu = malloc(strlen(effective_url) + 4);
                char *eu = effective_url;
                size_t el = strlen(eu);
                while (el > 0 && eu[el - 1] == '/') el--;
                sprintf(nu, "%.*s/v1", (int)el, eu);
                free(effective_url);
                effective_url = nu;
            }
        }
    }
    const json_node_t *probe = json_obj_get(fx, "probe");
    if (probe && probe->type == JSON_OBJECT) {
        const json_node_t *uf = json_obj_get(probe, "used_fallback");
        const char *rbu = msf_cu_fx_str(probe, "resolved_base_url");
        if (uf && uf->type == JSON_BOOL && uf->bool_val && rbu && *rbu) {
            free(effective_url);
            effective_url = strdup(rbu);
        }
    }
    const char *api_mode = msf_cu_fx_str(fx, "api_mode");
    msf_cu_ev_str(events, "api_mode", api_mode);
    const json_node_t *detected = probe ? json_obj_get(probe, "models") : NULL;
    size_t dcnt = (detected && detected->type == JSON_ARRAY) ? json_array_count(detected) : 0;
    char *model_name = NULL;
    if (dcnt == 1) {
        const char *conf = msf_cu_fx_str(fx, "input_confirm");
        msf_cu_ev_str(events, "input", conf);
        if (msf_cu_fx_bool(fx, "input_eof", 0)) {
            free(effective_url); free(base_url_t); free(api_key_t); free(owned_key);
            return msf_cu_render_events(events, NULL);
        }
        char *ct = msf_cu_trimdup(conf ? conf : "");
        for (char *p = ct; *p; p++) *p = (char)tolower((unsigned char)*p);
        if (strcmp(ct, "") == 0 || strcmp(ct, "y") == 0 || strcmp(ct, "yes") == 0) {
            const json_node_t *m0 = json_get(detected, 0);
            model_name = strdup((m0 && m0->type == JSON_STRING) ? m0->str_val : "");
        }
        free(ct);
        if (!model_name) {
            const char *lv = NULL;
            if (lines && lines->type == JSON_ARRAY && json_array_count(lines) > line_idx) {
                const json_node_t *v = json_get(lines, line_idx++);
                if (v && v->type == JSON_STRING) lv = v->str_val;
            }
            msf_cu_ev_str(events, "line", lv);
            model_name = msf_cu_trimdup(lv ? lv : "");
        }
    } else if (dcnt > 1) {
        const char *pick = msf_cu_fx_str(fx, "input_pick");
        msf_cu_ev_str(events, "input", pick);
        if (msf_cu_fx_bool(fx, "input_eof", 0)) {
            free(effective_url); free(base_url_t); free(api_key_t); free(owned_key);
            return msf_cu_render_events(events, NULL);
        }
        char *pt = msf_cu_trimdup(pick ? pick : "");
        int all_digit = *pt != '\0';
        for (char *p = pt; *p; p++) if (!isdigit((unsigned char)*p)) all_digit = 0;
        if (all_digit) {
            long n = strtol(pt, NULL, 10);
            if (n >= 1 && n <= (long)dcnt) {
                const json_node_t *mm = json_get(detected, (size_t)(n - 1));
                model_name = strdup((mm && mm->type == JSON_STRING) ? mm->str_val : "");
            }
        }
        if (!model_name) model_name = pt;
        else free(pt);
    } else {
        const char *lv = NULL;
        if (lines && lines->type == JSON_ARRAY && json_array_count(lines) > line_idx) {
            const json_node_t *v = json_get(lines, line_idx++);
            if (v && v->type == JSON_STRING) lv = v->str_val;
        }
        msf_cu_ev_str(events, "line", lv);
        model_name = msf_cu_trimdup(lv ? lv : "");
    }
    const char *ctx_raw = NULL;
    if (lines && lines->type == JSON_ARRAY && json_array_count(lines) > line_idx) {
        const json_node_t *v = json_get(lines, line_idx++);
        if (v && v->type == JSON_STRING) ctx_raw = v->str_val;
    }
    msf_cu_ev_str(events, "line", ctx_raw);
    char *ctx_trim = msf_cu_trimdup(ctx_raw ? ctx_raw : "");
    const char *name_raw = NULL;
    if (lines && lines->type == JSON_ARRAY && json_array_count(lines) > line_idx) {
        const json_node_t *v = json_get(lines, line_idx++);
        if (v && v->type == JSON_STRING) name_raw = v->str_val;
    }
    msf_cu_ev_str(events, "line", name_raw);
    char *name_trim = msf_cu_trimdup(name_raw ? name_raw : "");
    char *display_name = NULL;
    if (*name_trim) display_name = name_trim;
    else { free(name_trim); display_name = msf_cu_auto_name(effective_url); }
    long ctx_len = 0;
    int has_ctx = msf_cu_parse_context_length(ctx_trim, &ctx_len);
    free(ctx_trim);
    const char *custom_key_env = "";
    char *owned_custom_env = NULL;
    json_node_t *shared_arr = json_new_array();
    if (effective_key && *effective_key) {
        const char *known = msf_cu_fx_str(fx, "known_env");
        const char *computed = msf_cu_fx_str(fx, "computed_env");
        custom_key_env = (known && *known) ? known : (computed ? computed : "");
        const json_node_t *sh = json_obj_get(fx, "shared_envs");
        if (sh && sh->type == JSON_ARRAY) json_free(shared_arr), shared_arr = json_copy(sh);
        {
            json_node_t *ev = json_new_array();
            json_array_append(ev, json_new_string("store_secret"));
            json_array_append(ev, json_new_string(custom_key_env));
            json_array_append(ev, json_new_string(effective_url));
            json_array_append(events, ev);
        }
        if (msf_cu_fx_bool(fx, "store_fails", 0)) {
            json_free(shared_arr);
            free(display_name); free(model_name);
            free(effective_url); free(base_url_t); free(api_key_t); free(owned_key); free(owned_custom_env);
            return msf_cu_render_events(events, NULL);
        }
    }
    json_node_t *final_model = NULL;
    if (model_name && *model_name) {
        {
            json_node_t *ev = json_new_array();
            json_array_append(ev, json_new_string("save_choice"));
            json_array_append(ev, json_new_string(model_name));
            json_array_append(events, ev);
        }
        json_node_t *cfg = NULL;
        json_node_t *model = msf_cu_load_model_section(json_obj_get(fx, "load_cfg"), &cfg);
        if (!msf_cu_same_origin(msf_cu_fx_str(model, "base_url") ? msf_cu_fx_str(model, "base_url") : current_url, effective_url)) {
            json_obj_del(model, "api_key");
            json_obj_del(model, "api");
        }
        json_object_set(model, "provider", json_new_string("custom"));
        json_object_set(model, "base_url", json_new_string(effective_url));
        json_obj_del(model, "key_env");
        json_obj_del(model, "api_key_env");
        if (*custom_key_env) {
            char ref[512];
            snprintf(ref, sizeof(ref), "${%s}", custom_key_env);
            json_object_set(model, "api_key", json_new_string(ref));
        }
        if (api_mode && *api_mode) json_object_set(model, "api_mode", json_new_string(api_mode));
        else json_obj_del(model, "api_mode");
        {
            json_node_t *ev = json_new_array();
            json_array_append(ev, json_new_string("commit"));
            json_array_append(ev, json_copy(model));
            json_array_append(events, ev);
        }
        final_model = json_copy(model);
        json_free(cfg);
    } else {
        if (*base_url_t || *api_key_t) { json_node_t *ev = json_new_array(); json_array_append(ev, json_new_string("deactivate")); json_array_append(events, ev); }
        json_node_t *model = NULL;
        const json_node_t *raw_model = json_obj_get(fx, "config_model");
        if (raw_model && raw_model->type == JSON_OBJECT) model = json_copy(raw_model);
        else if (raw_model && raw_model->type == JSON_STRING && raw_model->str_val[0]) {
            model = json_new_object();
            json_object_set(model, "default", json_string(raw_model->str_val));
        } else if (raw_model && raw_model->type != JSON_NULL) {
            model = json_new_object();
            json_object_set(model, "default", json_copy(raw_model));
        } else model = json_new_object();
        {
            const char *mb = NULL;
            const json_node_t *mbn = json_obj_get(model, "base_url");
            if (mbn && mbn->type == JSON_STRING) mb = mbn->str_val;
            if (!msf_cu_same_origin(mb ? mb : current_url, effective_url)) {
                json_obj_del(model, "api_key");
                json_obj_del(model, "api");
            }
        }
        json_object_set(model, "provider", json_new_string("custom"));
        json_object_set(model, "base_url", json_new_string(effective_url));
        json_obj_del(model, "key_env");
        json_obj_del(model, "api_key_env");
        if (*custom_key_env) {
            char ref[512];
            snprintf(ref, sizeof(ref), "${%s}", custom_key_env);
            json_object_set(model, "api_key", json_new_string(ref));
        }
        if (api_mode && *api_mode) json_object_set(model, "api_mode", json_new_string(api_mode));
        else json_obj_del(model, "api_mode");
        final_model = model;
    }
    {
        json_node_t *ev = json_new_array();
        json_array_append(ev, json_new_string("save_custom"));
        json_array_append(ev, json_new_string(effective_url));
        json_array_append(ev, json_new_string(effective_key ? effective_key : ""));
        json_array_append(ev, json_new_string(model_name ? model_name : ""));
        if (has_ctx) json_array_append(ev, json_number_int((double)ctx_len)); else json_array_append(ev, json_new_null());
        json_array_append(ev, json_new_string(display_name ? display_name : ""));
        if (api_mode) json_array_append(ev, json_new_string(api_mode)); else json_array_append(ev, json_new_null());
        json_array_append(ev, json_new_string(custom_key_env));
        json_array_append(events, ev);
    }
    if (shared_arr && json_array_count(shared_arr) > 0) {
        size_t sn = json_array_count(shared_arr);
        for (size_t i = 0; i < sn; i++) {
            const json_node_t *sv = json_get(shared_arr, i);
            json_node_t *ev = json_new_array();
            json_array_append(ev, json_new_string("repoint"));
            json_array_append(ev, json_new_string((sv && sv->type == JSON_STRING) ? sv->str_val : ""));
            json_array_append(ev, json_new_string(custom_key_env));
            json_array_append(events, ev);
        }
        const json_node_t *lc2 = json_obj_get(fx, "load_cfg2");
        {
            json_node_t *ev = json_new_array();
            json_array_append(ev, json_new_string("save_config"));
            json_array_append(ev, lc2 ? json_copy(lc2) : json_new_object());
            json_array_append(events, ev);
        }
    }
    {
        json_node_t *ev = json_new_array();
        json_array_append(ev, json_new_string("prune_replaced"));
        json_array_append(ev, json_new_string(effective_url));
        json_array_append(ev, json_new_string(display_name ? display_name : ""));
        json_array_append(events, ev);
    }
    char *result = msf_cu_render_events(events, final_model);
    json_free(shared_arr);
    free(display_name);
    free(model_name);
    free(effective_url);
    free(base_url_t);
    free(api_key_t);
    free(owned_key);
    free(owned_custom_env);
    return result;
}

static int msf_cu_entry_discovered(const json_node_t *info) {
    if (!info || info->type != JSON_OBJECT) return 0;
    const json_node_t *md = json_obj_get(info, "models_discovered");
    if (md && md->type == JSON_BOOL && md->bool_val) return 1;
    const json_node_t *models = json_obj_get(info, "models");
    if (models && models->type == JSON_OBJECT) {
        const json_node_t *sent = json_obj_get(models, "__discovered_model_catalog__");
        if (sent && sent->type == JSON_BOOL && sent->bool_val) return 1;
    }
    return 0;
}

static int msf_cu_declared_nonempty(const json_node_t *value) {
    if (!value) return 0;
    if (value->type == JSON_STRING) {
        char *tr = msf_cu_trimdup(value->str_val);
        int ok = *tr != '\0';
        free(tr);
        return ok;
    }
    if (value->type == JSON_ARRAY) {
        for (size_t i = 0; i < json_array_count(value); i++) {
            const json_node_t *item = json_get(value, i);
            const json_node_t *cand = item;
            if (item && item->type == JSON_OBJECT) {
                const json_node_t *idn = json_obj_get(item, "id");
                if (idn && idn->type == JSON_STRING && idn->str_val[0]) {
                    char *tr = msf_cu_trimdup(idn->str_val);
                    int ok = *tr != '\0';
                    free(tr);
                    if (ok) return 1;
                    continue;
                }
                cand = json_obj_get(item, "name");
            }
            if (cand && cand->type == JSON_STRING) {
                char *tr = msf_cu_trimdup(cand->str_val);
                int ok = *tr != '\0';
                free(tr);
                if (ok) return 1;
            }
        }
    }
    return 0;
}

static long msf_cu_configured_ids(const json_node_t *cfg_models, json_node_t *out_arr) {
    long n = 0;
    if (!cfg_models) return 0;
    if (cfg_models->type == JSON_OBJECT) {
        for (size_t i = 0; i < cfg_models->c.count; i++) {
            const char *k = cfg_models->c.keys[i];
            if (strcmp(k, "__explicit_model_allowlist__") == 0 || strcmp(k, "__discovered_model_catalog__") == 0) continue;
            char *tr = msf_cu_trimdup(k);
            if (*tr) { json_array_append(out_arr, json_new_string(k)); n++; }
            free(tr);
        }
        return n;
    }
    if (cfg_models->type == JSON_ARRAY) {
        for (size_t i = 0; i < json_array_count(cfg_models); i++) {
            const json_node_t *item = json_get(cfg_models, i);
            const char *mid = NULL;
            char buf[512];
            if (item && item->type == JSON_OBJECT) {
                const json_node_t *idn = json_obj_get(item, "id");
                const json_node_t *nmn = json_obj_get(item, "name");
                const json_node_t *pick = NULL;
                if (idn && idn->type == JSON_STRING && idn->str_val[0]) pick = idn;
                if (!pick) pick = nmn;
                if (pick && pick->type == JSON_STRING) {
                    char *tr = msf_cu_trimdup(pick->str_val);
                    snprintf(buf, sizeof(buf), "%s", tr);
                    free(tr);
                    mid = buf;
                }
            } else if (item && item->type == JSON_STRING) {
                char *tr = msf_cu_trimdup(item->str_val);
                snprintf(buf, sizeof(buf), "%s", tr);
                free(tr);
                mid = buf;
            }
            if (mid && *mid) { json_array_append(out_arr, json_new_string(mid)); n++; }
            (void)buf;
        }
    }
    return n;
}

static char *msf_cu_slug(const char *display_name, const char *provider_key) {
    const char *ident_src = (provider_key && *provider_key) ? provider_key : (display_name ? display_name : "");
    char *ident = msf_cu_trimdup(ident_src);
    for (char *p = ident; *p; p++) {
        *p = (char)tolower((unsigned char)*p);
        if (*p == ' ') *p = '-';
    }
    if (strncmp(ident, "custom:", 7) == 0) return ident;
    char *out = malloc(strlen(ident) + 8);
    if (!out) { free(ident); return strdup("custom:"); }
    sprintf(out, "custom:%s", ident);
    free(ident);
    return out;
}

char *msf_model_flow_named_custom(const struct json_t *fx) {
    json_node_t *events = json_array();
    const json_node_t *info = json_obj_get(fx, "provider_info");
    if (!info || info->type != JSON_OBJECT) { json_free(events); return strdup("{\"events\":[]}"); }
    const char *name = msf_cu_fx_str(info, "name");
    const char *base_url_v = msf_cu_fx_str(info, "base_url");
    const char *api_mode_v = msf_cu_fx_str(info, "api_mode");
    const char *info_key = msf_cu_fx_str(info, "api_key");
    const char *key_env_v = msf_cu_fx_str(info, "key_env");
    const char *saved_model_v = msf_cu_fx_str(info, "model");
    char *provider_key_t = msf_cu_trimdup(msf_cu_fx_str(info, "provider_key") ? msf_cu_fx_str(info, "provider_key") : "");
    const char *api_key = info_key ? info_key : "";
    char *owned_api_key = NULL;
    if (!*api_key && key_env_v && *key_env_v) {
        const char *sv = msf_cu_fx_str(fx, "secret_value");
        api_key = sv ? sv : "";
    }
    char *config_api_key = NULL;
    {
        const char *ref = msf_cu_fx_str(info, "api_key_ref");
        char *ref_t = msf_cu_trimdup(ref ? ref : "");
        char *ke_t = msf_cu_trimdup(key_env_v ? key_env_v : "");
        char *ik_t = msf_cu_trimdup(info_key ? info_key : "");
        char *ak_t = msf_cu_trimdup(api_key);
        if (*ref_t) config_api_key = ref_t;
        else if (*ke_t && !*ik_t) {
            config_api_key = malloc(strlen(ke_t) + 4);
            sprintf(config_api_key, "${%s}", ke_t);
            free(ref_t);
        } else {
            config_api_key = ak_t;
            free(ref_t);
            ak_t = NULL;
        }
        free(ke_t); free(ik_t); free(ak_t);
    }
    const json_node_t *disc_node = json_obj_get(info, "discover_models");
    int discover = 1;
    if (disc_node) {
        if (disc_node->type == JSON_STRING) {
            char *low = strdup(disc_node->str_val);
            for (char *p = low; *p; p++) *p = (char)tolower((unsigned char)*p);
            discover = !(strcmp(low, "false") == 0 || strcmp(low, "no") == 0 || strcmp(low, "0") == 0);
            free(low);
        } else if (disc_node->type == JSON_BOOL) discover = disc_node->bool_val ? 1 : 0;
        else if (disc_node->type == JSON_NUMBER) discover = disc_node->num_val != 0;
        else if (disc_node->type == JSON_NULL) discover = 1;
        else discover = 1;
    }
    const json_node_t *cfg_models = json_obj_get(info, "models");
    int discovered_flag = msf_cu_entry_discovered(info);
    int explicit_catalog = 0;
    if (!discovered_flag && cfg_models) {
        if (cfg_models->type == JSON_STRING) {
            char *tr = msf_cu_trimdup(cfg_models->str_val);
            explicit_catalog = *tr != '\0';
            free(tr);
        } else if (cfg_models->type == JSON_ARRAY) {
            explicit_catalog = msf_cu_declared_nonempty(cfg_models);
        }
    }
    json_node_t *configured = json_new_array();
    msf_cu_configured_ids(cfg_models, configured);
    json_node_t *models = NULL;
    int native_empty = 0;
    char *owned_models = NULL;
    (void)owned_models;
    if (!discover) {
        if (json_array_count(configured) > 0) models = json_copy(configured);
        else {
            models = json_new_array();
            if (saved_model_v && *saved_model_v) json_array_append(models, json_new_string(saved_model_v));
        }
    } else {
        const char *probe_key = msf_cu_fx_str(fx, "probe_key");
        if (!probe_key) probe_key = "";
        json_node_t *candidate = json_new_object();
        const json_node_t *oh = json_obj_get(fx, "ollama_headers");
        if (oh && oh->type == JSON_OBJECT) {
            for (size_t i = 0; i < oh->c.count; i++) json_object_set(candidate, oh->c.keys[i], json_copy(oh->c.items[i]));
        }
        json_node_t *extra = json_new_object();
        {
            const json_node_t *eh = json_obj_get(info, "extra_headers");
            if (eh && eh->type == JSON_OBJECT && eh->c.count > 0) {
                for (size_t i = 0; i < eh->c.count; i++) {
                    json_node_t *hv = eh->c.items[i];
                    if (!hv || hv->type == JSON_NULL) continue;
                    const char *hvs = NULL;
                    char hbuf[512];
                    if (hv->type == JSON_STRING) hvs = hv->str_val;
                    else if (hv->type == JSON_NUMBER) { char *s = json_serialize((json_node_t *)hv); snprintf(hbuf, sizeof(hbuf), "%s", s ? s : ""); free(s); hvs = hbuf; }
                    else if (hv->type == JSON_BOOL) hvs = hv->bool_val ? "True" : "False";
                    else continue;
                    json_object_set(extra, eh->c.keys[i], json_new_string(hvs));
                }
            }
        }
        for (size_t i = 0; i < extra->c.count; i++) {
            const char *ek = extra->c.keys[i];
            for (size_t j = 0; j < candidate->c.count; j++) {
                int ci = 1;
                const char *a = candidate->c.keys[j], *b = ek;
                while (*a && *b) { if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) { ci = 0; break; } a++; b++; }
                if (ci && *a == *b) { json_obj_del(candidate, candidate->c.keys[j]); j--; }
            }
            json_object_set(candidate, ek, json_copy(extra->c.items[i]));
        }
        int caller_has_auth = 0;
        for (size_t i = 0; i < extra->c.count; i++) {
            const char *ek = extra->c.keys[i];
            int ci = 1;
            const char *lit = "authorization";
            size_t k = 0;
            while (ek[k] && lit[k]) { if (tolower((unsigned char)ek[k]) != lit[k]) { ci = 0; break; } k++; }
            if (ci && ek[k] == lit[k]) caller_has_auth = 1;
        }
        if (*probe_key && !caller_has_auth) {
            for (size_t j = 0; j < candidate->c.count; j++) {
                const char *ck = candidate->c.keys[j];
                int ci = 1;
                const char *lit = "authorization";
                size_t k = 0;
                while (ck[k] && lit[k]) { if (tolower((unsigned char)ck[k]) != lit[k]) { ci = 0; break; } k++; }
                if (ci && ck[k] == lit[k]) { json_obj_del(candidate, ck); j--; }
            }
            char authv[1024];
            snprintf(authv, sizeof(authv), "Bearer %s", probe_key);
            json_object_set(candidate, "Authorization", json_new_string(authv));
        }
        int use_native = msf_cu_fx_bool(fx, "use_native", 0);
        json_node_t *live = NULL;
        int live_owned = 0;
        if (use_native) {
            if (explicit_catalog && json_array_count(configured) > 0) {
                live = json_copy(configured);
                live_owned = 1;
            } else {
                const json_node_t *om = json_obj_get(fx, "ollama_models");
                native_empty = (om && om->type == JSON_ARRAY && json_array_count(om) == 0) ? 1 : 0;
                if (!om || om->type == JSON_NULL) {
                    live = (json_node_t *)json_obj_get(fx, "fetch_models");
                    native_empty = 0;
                } else live = (json_node_t *)om;
            }
        } else {
            live = (json_node_t *)json_obj_get(fx, "fetch_models");
        }
        if (live && live->type == JSON_ARRAY && json_array_count(live) > 0) {
            json_node_t *ev = json_new_array();
            json_array_append(ev, json_new_string("save_discovered"));
            json_array_append(ev, json_new_string(base_url_v ? base_url_v : ""));
            json_array_append(ev, json_number_int((double)json_array_count(live)));
            json_array_append(ev, json_new_string(api_mode_v ? api_mode_v : ""));
            const char *ci = msf_cu_fx_str(fx, "cred_identity");
            json_array_append(ev, json_new_string(ci ? ci : ""));
            json_array_append(events, ev);
        }
        if (explicit_catalog) models = json_copy(configured);
        else if (native_empty) models = json_new_array();
        else if (live && live->type == JSON_ARRAY && json_array_count(live) > 0) models = json_copy(live);
        else models = json_copy(configured);
        if (live_owned && live) json_free(live);
        json_free(candidate);
        json_free(extra);
    }
    json_free(configured);
    char *model_name_owned = NULL;
    const char *model_name = NULL;
    size_t model_count = (models && models->type == JSON_ARRAY) ? json_array_count(models) : 0;
    if (model_count > 0) {
        const json_node_t *rl_node = json_obj_get(fx, "radiolist_idx");
        json_node_t *ev = json_new_array();
        json_array_append(ev, json_new_string("radiolist"));
        if (rl_node && rl_node->type == JSON_NUMBER) json_array_append(ev, rl_node->int_lit ? json_number_int(rl_node->num_val) : json_new_number(rl_node->num_val));
        else json_array_append(ev, json_new_null());
        json_array_append(events, ev);
        if (rl_node && rl_node->type == JSON_NUMBER) {
            long idx = (long)rl_node->num_val;
            if (idx < 0 || idx >= (long)model_count) {
                if (models) json_free(models);
                free(config_api_key); free(provider_key_t); free(owned_api_key);
                return msf_cu_render_events(events, NULL);
            }
            const json_node_t *mv = json_get(models, (size_t)idx);
            model_name = (mv && mv->type == JSON_STRING) ? mv->str_val : "";
        } else {
            const char *input_str = msf_cu_fx_str(fx, "input_str");
            json_node_t *ev2 = json_new_array();
            json_array_append(ev2, json_new_string("input"));
            if (input_str) json_array_append(ev2, json_new_string(input_str)); else json_array_append(ev2, json_new_null());
            json_array_append(events, ev2);
            if (msf_cu_fx_bool(fx, "input_eof", 0)) {
                if (models) json_free(models);
                free(config_api_key); free(provider_key_t); free(owned_api_key);
                return msf_cu_render_events(events, NULL);
            }
            char *val = msf_cu_trimdup(input_str ? input_str : "");
            if (!*val) {
                free(val);
                if (models) json_free(models);
                free(config_api_key); free(provider_key_t); free(owned_api_key);
                return msf_cu_render_events(events, NULL);
            }
            char *endp = NULL;
            long v = strtol(val, &endp, 10);
            int bad = (!endp || *endp != '\0');
            free(val);
            if (bad) {
                if (models) json_free(models);
                free(config_api_key); free(provider_key_t); free(owned_api_key);
                return msf_cu_render_events(events, NULL);
            }
            long idx = v - 1;
            if (idx < 0 || idx >= (long)model_count) {
                if (models) json_free(models);
                free(config_api_key); free(provider_key_t); free(owned_api_key);
                return msf_cu_render_events(events, NULL);
            }
            const json_node_t *mv = json_get(models, (size_t)idx);
            model_name = (mv && mv->type == JSON_STRING) ? mv->str_val : "";
        }
        model_name_owned = strdup(model_name ? model_name : "");
        model_name = model_name_owned;
    } else if (saved_model_v && *saved_model_v && !native_empty) {
        const char *askv = msf_cu_fx_str(fx, "ask_model");
        msf_cu_ev_str(events, "ask", askv);
        if (!askv) {
            if (models) json_free(models);
            free(config_api_key); free(provider_key_t); free(owned_api_key);
            return msf_cu_render_events(events, NULL);
        }
        model_name = *askv ? askv : saved_model_v;
        model_name_owned = strdup(model_name ? model_name : "");
        model_name = model_name_owned;
    } else {
        const char *askv = msf_cu_fx_str(fx, "ask_model");
        msf_cu_ev_str(events, "ask", askv);
        if (!askv || !*askv) {
            if (models) json_free(models);
            free(config_api_key); free(provider_key_t); free(owned_api_key);
            return msf_cu_render_events(events, NULL);
        }
        model_name = askv;
        model_name_owned = strdup(model_name ? model_name : "");
        model_name = model_name_owned;
    }
    if (models) json_free(models);
    {
        json_node_t *ev = json_new_array();
        json_array_append(ev, json_new_string("save_choice"));
        json_array_append(ev, json_new_string(model_name ? model_name : ""));
        json_array_append(events, ev);
    }
    json_node_t *cfg = NULL;
    json_node_t *model = msf_cu_load_model_section(json_obj_get(fx, "load_cfg"), &cfg);
    json_node_t *prior = json_copy(model);
    json_obj_del(model, "key_env");
    json_obj_del(model, "api_key_env");
    if (provider_key_t && *provider_key_t) {
        char *slug = msf_cu_slug(name ? name : "", provider_key_t);
        json_object_set(model, "provider", json_new_string(slug));
        free(slug);
        json_obj_del(model, "base_url");
        json_obj_del(model, "api_key");
    } else {
        json_object_set(model, "provider", json_new_string("custom"));
        const char *bref = msf_cu_fx_str(info, "base_url_ref");
        char *bref_t = msf_cu_trimdup(bref ? bref : "");
        const char *resolved_base = *bref_t ? bref_t : (base_url_v ? base_url_v : "");
        char *rb_t = msf_cu_trimdup(resolved_base);
        json_object_set(model, "base_url", json_new_string(rb_t));
        if (config_api_key && *config_api_key) {
            json_object_set(model, "api_key", json_new_string(config_api_key));
        } else {
            const char *pp = msf_cu_fx_str(prior, "provider");
            char *pp_t = msf_cu_trimdup(pp ? pp : "");
            const char *pb = msf_cu_fx_str(prior, "base_url");
            char norm_prior[2048], norm_cur[2048];
            msf_cu_normalize_route(pb ? pb : "", norm_prior, sizeof(norm_prior));
            msf_cu_normalize_route(rb_t, norm_cur, sizeof(norm_cur));
            for (char *p = pp_t; *p; p++) *p = (char)tolower((unsigned char)*p);
            int same_route = strcmp(pp_t, "custom") == 0 && strcmp(norm_prior, norm_cur) == 0;
            free(pp_t);
            if (!same_route) {
                json_node_t *ev = json_new_array();
                json_array_append(ev, json_new_string("clear_creds"));
                json_array_append(ev, json_new_bool(0));
                json_array_append(events, ev);
                json_obj_del(model, "api_key");
                json_obj_del(model, "api");
                json_obj_del(model, "key_env");
                json_obj_del(model, "api_key_env");
            }
        }
        free(bref_t);
        free(rb_t);
    }
    json_free(prior);
    if (api_mode_v && *api_mode_v) json_object_set(model, "api_mode", json_new_string(api_mode_v));
    else json_obj_del(model, "api_mode");
    {
        json_node_t *ev = json_new_array();
        json_array_append(ev, json_new_string("commit"));
        json_array_append(ev, json_copy(model));
        json_array_append(events, ev);
    }
    if (provider_key_t && *provider_key_t) {
        json_node_t *cfg2 = NULL;
        const json_node_t *lc2 = json_obj_get(fx, "load_cfg2");
        cfg2 = (lc2 && lc2->type == JSON_OBJECT) ? json_copy(lc2) : json_new_object();
        json_node_t *providers = json_obj_get(cfg2, "providers");
        json_t *entry = (providers && providers->type == JSON_OBJECT) ? json_obj_get(providers, provider_key_t) : NULL;
        if (entry && entry->type == JSON_OBJECT) {
            json_object_set(entry, "default_model", json_new_string(model_name ? model_name : ""));
            const char *ref_v = msf_cu_fx_str(info, "api_key_ref");
            char *ref_t = msf_cu_trimdup(ref_v ? ref_v : "");
            char *ik_t = msf_cu_trimdup(msf_cu_fx_str(info, "api_key") ? msf_cu_fx_str(info, "api_key") : "");
            int had_inline = *ref_t || *ik_t;
            free(ref_t); free(ik_t);
            const char *ek = msf_cu_fx_str(entry, "api_key");
            char *ek_t = msf_cu_trimdup(ek ? ek : "");
            if (had_inline && config_api_key && *config_api_key && !*ek_t)
                json_object_set(entry, "api_key", json_new_string(config_api_key));
            free(ek_t);
            const char *eke = msf_cu_fx_str(entry, "key_env");
            char *eke_t = msf_cu_trimdup(eke ? eke : "");
            if (key_env_v && *key_env_v && !*eke_t) json_object_set(entry, "key_env", json_new_string(key_env_v));
            free(eke_t);
            json_node_t *ev = json_new_array();
            json_array_append(ev, json_new_string("save_config"));
            json_array_append(ev, json_copy(cfg2));
            json_array_append(events, ev);
        }
        json_free(cfg2);
    } else {
        json_node_t *ev = json_new_array();
        json_array_append(ev, json_new_string("save_custom"));
        json_array_append(ev, json_new_string(base_url_v ? base_url_v : ""));
        json_array_append(ev, json_new_string(config_api_key ? config_api_key : ""));
        json_array_append(ev, json_new_string(model_name ? model_name : ""));
        json_array_append(ev, json_new_string(api_mode_v ? api_mode_v : ""));
        json_array_append(events, ev);
    }
    if (cfg) json_free(cfg);
    free(model_name_owned);
    free(config_api_key);
    free(provider_key_t);
    free(owned_api_key);
    return msf_cu_render_events(events, NULL);
}
