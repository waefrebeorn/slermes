/*
 * model_setup_flows.c - C home for upstream Hermes hermes_cli/model_setup_flows.py.
 * PoP: w16_modelsetup_5e0304_nous_login_args @ hermes_cli/model_setup_flows.py:_nous_login_args
 * PoP: w16_modelsetup_5e0304_select_zai_endpoint @ hermes_cli/model_setup_flows.py:_select_zai_endpoint
 *
 * Faithful ports of two pure helpers: the Nous login-argument normaliser and
 * the Z.AI endpoint picker's pure selection logic. Interactive prompting and
 * I/O are injected by the caller (fixture) rather than performed here.
 */
#include "hermes_json.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_w16_modelsetup_5e0304.h"

static char *dupstr(const char *s) {
    size_t n = s ? strlen(s) : 0;
    char *p = (char *)malloc(n + 1);
    if (p) { if (n) memcpy(p, s, n); p[n] = '\0'; }
    return p;
}

static int truthy(const json_t *v) {
    if (!v || v->type == JSON_NULL) return 0;
    switch (v->type) {
        case JSON_BOOL:   return v->bool_val ? 1 : 0;
        case JSON_NUMBER: return v->num_val != 0.0;
        case JSON_STRING: return v->str_val && v->str_val[0] ? 1 : 0;
        case JSON_ARRAY:
        case JSON_OBJECT: return v->c.count != 0;
        default:          return 0;
    }
}

/* Trim ASCII whitespace from both ends; returns the ORIGINAL allocation start. */
static char *strip_inplace(char *s) {
    if (!s) return s;
    size_t n = strlen(s), lead = 0;
    while (lead < n && isspace((unsigned char)s[lead])) lead++;
    if (lead) memmove(s, s + lead, n - lead + 1);
    n -= lead;
    while (n && isspace((unsigned char)s[n - 1])) n--;
    s[n] = '\0';
    return s;
}

/* rstrip only '/' characters; returns the ORIGINAL allocation start. */
static char *rstrip_slash(char *s) {
    if (!s) return s;
    size_t n = strlen(s);
    while (n && s[n - 1] == '/') n--;
    s[n] = '\0';
    return s;
}

struct json_t *w16_modelsetup_5e0304_nous_login_args(const struct json_t *args) {
    json_t *res = json_object();
    const char *str_keys[] = {"portal_url", "inference_url", "client_id", "scope", "ca_bundle"};
    for (size_t i = 0; i < sizeof(str_keys) / sizeof(str_keys[0]); i++) {
        json_t *v = json_obj_get(args, str_keys[i]);
        json_set(res, str_keys[i], v && v->type != JSON_NULL ? json_copy(v) : json_null());
    }
    json_set(res, "no_browser", json_bool(truthy(json_obj_get(args, "no_browser"))));
    json_set(res, "insecure", json_bool(truthy(json_obj_get(args, "insecure"))));
    json_t *timeout = json_obj_get(args, "timeout");
    if (timeout && timeout->type != JSON_NULL && truthy(timeout))
        json_set(res, "timeout", json_copy(timeout));
    else
        json_set(res, "timeout", json_number(15.0));
    return res;
}

/* (label, url) pairs from hermes_cli.auth.ZAI_ENDPOINTS, in declared order. */
static const char *const ZAI_LABELS[4] = {
    "Global", "China", "Global (Coding Plan)", "China (Coding Plan)"
};
static const char *const ZAI_URLS[4] = {
    "https://api.z.ai/api/paas/v4",
    "https://open.bigmodel.cn/api/paas/v4",
    "https://api.z.ai/api/coding/paas/v4",
    "https://open.bigmodel.cn/api/coding/paas/v4"
};
#define ZAI_COUNT 4

struct json_t *w16_modelsetup_5e0304_select_zai_endpoint(const char *current_base,
                                                         const struct json_t *selected,
                                                         const char *override) {
    char *norm = strip_inplace(dupstr(current_base ? current_base : ""));
    rstrip_slash(norm);
    int default_idx = 0;
    int matched = 0;
    for (int i = 0; i < ZAI_COUNT; i++) {
        char *u = rstrip_slash(dupstr(ZAI_URLS[i]));
        if (strcmp(norm, u) == 0) { default_idx = i; matched = 1; }
        free(u);
        if (matched) break;
    }
    if (!matched && norm[0]) default_idx = ZAI_COUNT;
    free(norm);
    (void)default_idx;  /* the picker's default is caller-injected via `selected` */

    int sel;
    if (!selected || selected->type == JSON_NULL) {
        return json_string(current_base ? current_base : "");
    }
    sel = (int)selected->num_val;

    if (sel != ZAI_COUNT) {
        int idx = sel < 0 ? ZAI_COUNT + sel : sel;
        if (idx < 0 || idx >= ZAI_COUNT)
            return NULL;  /* python IndexError on options[sel] */
        char *u = rstrip_slash(dupstr(ZAI_URLS[idx]));
        json_t *res = json_string(u);
        free(u);
        return res;
    }
    const char *ov = override ? override : "";
    if (!ov[0]) return json_string(current_base ? current_base : "");
    if (strncmp(ov, "http://", 7) != 0 && strncmp(ov, "https://", 8) != 0)
        return json_string(current_base ? current_base : "");
    char *o = rstrip_slash(dupstr(ov));
    json_t *res = json_string(o);
    free(o);
    return res;
}

/* ── Interactive provider flows: seam results arrive as fixture params ─────
 * The python bodies import their seams (auth state, login helpers, catalog
 * fetchers, the model picker, persist helpers) at call time; the gate twins
 * stub those seams with the same fixture values and record the persist/prompt
 * calls. These ports compute the identical event render from the fixture:
 * ["login", provider] / ["login", provider, "force"] / ["choice", choice] /
 * ["prompt", selected|null] / ["activate", provider, selected, base_url] /
 * ["activate_none", provider]. Model-list fetching is a seam whose result
 * only feeds the picker, so it is not re-rendered here. */

int msf_oauth_gate(struct json_t *events, int logged_in, int login_ok,
                   long curses_idx, const char *ask_raw,
                   int has_recheck, int recheck_ok,
                   const char *label);

static int msf_fx_bool(const struct json_t *fx, const char *key, int def) {
    const struct json_t *v = fx ? json_obj_get(fx, key) : NULL;
    if (!v || v->type == JSON_NULL) return def;
    return truthy(v);
}

static const char *msf_fx_str(const struct json_t *fx, const char *key) {
    const struct json_t *v = fx ? json_obj_get(fx, key) : NULL;
    return (v && v->type == JSON_STRING) ? v->str_val : NULL;
}

static long msf_fx_long_or(const struct json_t *fx, const char *key, long def) {
    const struct json_t *v = fx ? json_obj_get(fx, key) : NULL;
    if (!v || v->type != JSON_NUMBER) return def;
    return (long)v->num_val;
}

static void msf_ev_prompt(json_node_t *events, const json_node_t *selected) {
    json_node_t *ev = json_new_array();
    json_array_append(ev, json_new_string("prompt"));
    if (selected && selected->type == JSON_STRING) json_array_append(ev, json_new_string(selected->str_val));
    else json_array_append(ev, json_new_null());
    json_array_append(events, ev);
}

static void msf_ev_activate(json_node_t *events, const char *provider, const json_node_t *selected, const char *base_url) {
    const char *sel = (selected && selected->type == JSON_STRING) ? selected->str_val : NULL;
    json_node_t *ev = json_new_array();
    if (sel && *sel) {
        json_array_append(ev, json_new_string("activate"));
        json_array_append(ev, json_new_string(provider));
        json_array_append(ev, json_new_string(sel));
        json_array_append(ev, json_new_string(base_url ? base_url : ""));
    } else {
        json_array_append(ev, json_new_string("activate_none"));
        json_array_append(ev, json_new_string(provider));
    }
    json_array_append(events, ev);
}

static char *msf_render_events(json_node_t *events) {
    json_node_t *root = json_new_object();
    json_object_set(root, "events", events);
    char *ser = json_serialize(root);
    json_free(root);
    return ser;
}

char *msf_model_flow_qwen_oauth(const struct json_t *fx) {
    json_node_t *events = json_new_array();
    if (msf_fx_bool(fx, "logged_in", 0)) {
        const json_node_t *selected = json_obj_get(fx, "selected");
        msf_ev_prompt(events, selected);
        msf_ev_activate(events, "qwen-oauth", selected, "https://portal.qwen.ai/v1");
    }
    return msf_render_events(events);
}

char *msf_model_flow_xai_oauth(const struct json_t *fx) {
    json_node_t *events = json_new_array();
    long curses_idx = msf_fx_long_or(fx, "curses_idx", -1);
    int gate = msf_oauth_gate(events, msf_fx_bool(fx, "logged_in", 0),
                              msf_fx_bool(fx, "login_ok", 0), curses_idx,
                              msf_fx_str(fx, "ask"), 0, 0, "xai-oauth");
    if (gate < 0) { json_free(events); return NULL; }
    if (!gate) return msf_render_events(events);
    const char *base_url = "https://api.x.ai/v1";
    char *owned_base = NULL;
    if (msf_fx_bool(fx, "creds_ok", 0)) {
        const char *cb = msf_fx_str(fx, "creds_base");
        char *v = strip_inplace(dupstr(cb ? cb : ""));
        rstrip_slash(v);
        if (*v) { owned_base = v; base_url = v; } else free(v);
    }
    const json_node_t *selected = json_obj_get(fx, "selected");
    msf_ev_prompt(events, selected);
    msf_ev_activate(events, "xai-oauth", selected, base_url);
    free(owned_base);
    return msf_render_events(events);
}

char *msf_model_flow_openai_codex(const struct json_t *fx) {
    json_node_t *events = json_new_array();
    long curses_idx = msf_fx_long_or(fx, "curses_idx", -1);
    int gate = msf_oauth_gate(events, msf_fx_bool(fx, "logged_in", 0),
                              msf_fx_bool(fx, "login_ok", 0), curses_idx,
                              msf_fx_str(fx, "ask"), 1,
                              msf_fx_bool(fx, "logged_in_after", 0), "openai-codex");
    if (gate < 0) { json_free(events); return NULL; }
    if (!gate) return msf_render_events(events);
    const json_node_t *selected = json_obj_get(fx, "selected");
    msf_ev_prompt(events, selected);
    msf_ev_activate(events, "openai-codex", selected, "https://chatgpt.com/backend-api/codex");
    return msf_render_events(events);
}
