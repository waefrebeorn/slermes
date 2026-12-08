/*
 * model_setup_flows_custom.c — C home for upstream Hermes hermes_cli/model_setup_flows_custom.py.
 * STATUS: C HOME CREATED — behavior port PENDING. This file is provenance,
 *          not verified parity. It is deliberately not linked into the build.
 * PoP: hermes_cli_model_setup_flows_custom_pending @ hermes_cli/model_setup_flows_custom.py:<module>
 */
#include <stddef.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "hermes_json.h"

void hermes_cli_model_setup_flows_custom_port_pending(void) { (void)0; }

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "hermes_json.h"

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
        if (has_ctx) json_array_append(ev, json_new_number((double)ctx_len)); else json_array_append(ev, json_new_null());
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
