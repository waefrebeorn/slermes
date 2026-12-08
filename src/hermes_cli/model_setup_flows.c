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

static void msf_ev_finish(json_node_t *events, const char *provider, const json_node_t *selected,
                          const char *base_url, const char *api_mode, int drop_base, int drop_api) {
    const char *sel = (selected && selected->type == JSON_STRING) ? selected->str_val : NULL;
    json_node_t *ev = json_new_array();
    if (!sel || !*sel) {
        json_array_append(ev, json_new_string("finish_none"));
        json_array_append(ev, json_new_string(provider));
    } else {
        json_array_append(ev, json_new_string("finish"));
        json_array_append(ev, json_new_string(provider));
        json_array_append(ev, json_new_string(sel));
        if (base_url) json_array_append(ev, json_new_string(base_url)); else json_array_append(ev, json_new_null());
        if (api_mode) json_array_append(ev, json_new_string(api_mode)); else json_array_append(ev, json_new_null());
        json_array_append(ev, json_new_bool(drop_base ? 1 : 0));
        json_array_append(ev, json_new_bool(drop_api ? 1 : 0));
    }
    json_array_append(events, ev);
}

static void msf_ev_ensure(json_node_t *events, const json_t *fx) {
    json_node_t *ev = json_new_array();
    json_array_append(ev, json_new_string("ensure_key"));
    const char *ex = msf_fx_str(fx, "existing_key");
    const char *rs = msf_fx_str(fx, "resolved_key");
    if (ex) json_array_append(ev, json_new_string(ex)); else json_array_append(ev, json_new_null());
    if (rs) json_array_append(ev, json_new_string(rs)); else json_array_append(ev, json_new_null());
    json_array_append(ev, json_new_bool(msf_fx_bool(fx, "abort", 0)));
    json_array_append(events, ev);
}

char *msf_model_flow_openrouter(const struct json_t *fx) {
    json_node_t *events = json_new_array();
    msf_ev_ensure(events, fx);
    if (msf_fx_bool(fx, "abort", 0)) return msf_render_events(events);
    const json_node_t *selected = json_obj_get(fx, "selected");
    msf_ev_prompt(events, selected);
    msf_ev_finish(events, "openrouter", selected, "https://openrouter.ai/api/v1", "chat_completions", 0, 0);
    return msf_render_events(events);
}

char *msf_model_flow_ai_gateway(const struct json_t *fx) {
    json_node_t *events = json_new_array();
    {
        json_node_t *ev = json_new_array();
        json_array_append(ev, json_new_string("api_key"));
        const char *rs = msf_fx_str(fx, "resolved_key");
        if (rs) json_array_append(ev, json_new_string(rs)); else json_array_append(ev, json_new_null());
        json_array_append(ev, json_new_bool(msf_fx_bool(fx, "abort", 0)));
        json_array_append(events, ev);
    }
    if (msf_fx_bool(fx, "abort", 0)) return msf_render_events(events);
    const json_node_t *selected = json_obj_get(fx, "selected");
    msf_ev_prompt(events, selected);
    msf_ev_finish(events, "ai-gateway", selected, "https://ai-gateway.vercel.sh/v1", "chat_completions", 0, 0);
    return msf_render_events(events);
}

char *msf_model_flow_kimi(const struct json_t *fx) {
    json_node_t *events = json_new_array();
    msf_ev_ensure(events, fx);
    if (msf_fx_bool(fx, "abort", 0)) return msf_render_events(events);
    const char *resolved = msf_fx_str(fx, "resolved_key");
    int is_coding = resolved && strncmp(resolved, "sk-kimi-", 8) == 0;
    const char *effective_base = is_coding ? "https://api.kimi.com/coding" : "https://api.moonshot.ai/v1";
    const char *env_base = msf_fx_str(fx, "env_base");
    if (env_base && *env_base) {
        json_node_t *ev = json_new_array();
        json_array_append(ev, json_new_string("save_env"));
        json_array_append(ev, json_new_string("KIMI_BASE_URL"));
        json_array_append(ev, json_new_string(""));
        json_array_append(events, ev);
    }
    const json_node_t *models = json_obj_get(fx, is_coding ? "models_coding" : "models_moonshot");
    json_node_t *selected = NULL;
    int have_selected = 0;
    if (models && models->type == JSON_ARRAY && json_array_count(models) > 0) {
        selected = (json_node_t *)json_obj_get(fx, "selected");
        have_selected = 1;
        msf_ev_prompt(events, selected);
        msf_ev_finish(events, "kimi-coding", selected, effective_base, NULL, 0, 1);
    } else {
        const char *askv = msf_fx_str(fx, "ask_value");
        json_node_t *ev = json_new_array();
        json_array_append(ev, json_new_string("ask"));
        if (askv) json_array_append(ev, json_new_string(askv)); else json_array_append(ev, json_new_null());
        json_array_append(events, ev);
        json_node_t *wrap = askv ? json_new_string(askv) : json_new_null();
        msf_ev_finish(events, "kimi-coding", wrap, effective_base, NULL, 0, 1);
        json_free(wrap);
        have_selected = 1;
    }
    (void)have_selected;
    return msf_render_events(events);
}

char *msf_model_flow_stepfun(const struct json_t *fx) {
    json_node_t *events = json_new_array();
    msf_ev_ensure(events, fx);
    if (msf_fx_bool(fx, "abort", 0)) { json_node_t *_r = json_new_object(); json_object_set(_r, "events", events); const json_node_t *_cm = json_obj_get(fx, "config_model"); json_object_set(_r, "config_model", _cm ? json_copy(_cm) : json_new_null()); char *_s = json_serialize(_r); json_free(_r); return _s; }
    const char *env_base = msf_fx_str(fx, "env_base");
    char current_base_buf[1024];
    const char *current_base = env_base ? env_base : "";
    if (!*current_base) {
        const json_node_t *mc = json_obj_get(fx, "config_model");
        const char *mb = (mc && mc->type == JSON_OBJECT) ? msf_fx_str(mc, "base_url") : NULL;
        char *tr = strip_inplace(dupstr(mb ? mb : ""));
        snprintf(current_base_buf, sizeof(current_base_buf), "%s", tr);
        free(tr);
        current_base = current_base_buf;
    }
    const char *infer_input = *current_base ? current_base : "https://api.stepfun.ai/step_plan/v1";
    char infer_low[1024];
    snprintf(infer_low, sizeof(infer_low), "%s", infer_input);
    for (char *p = infer_low; *p; p++) *p = (char)tolower((unsigned char)*p);
    const char *current_region = strstr(infer_low, "api.stepfun.com") ? "china" : "international";
    long region_idx = msf_fx_long_or(fx, "region_idx", -9999);
    const json_node_t *rnode = json_obj_get(fx, "region_idx");
    int region_is_null = !rnode || rnode->type == JSON_NULL;
    const char *region_keys[3];
    const char *region_sel_key = NULL;
    if (region_is_null) {
        { json_node_t *_r = json_new_object(); json_object_set(_r, "events", events); const json_node_t *_cm = json_obj_get(fx, "config_model"); json_object_set(_r, "config_model", _cm ? json_copy(_cm) : json_new_null()); char *_s = json_serialize(_r); json_free(_r); return _s; }
    }
    {
        const char *ordered[3];
        int oi = 0;
        if (strcmp(current_region, "international") == 0) { ordered[oi++] = "international"; ordered[oi++] = "china"; }
        else { ordered[oi++] = "china"; ordered[oi++] = "international"; }
        ordered[oi++] = "cancel";
        long idx = region_idx;
        if (idx < 0) idx += 3;
        if (idx < 0 || idx >= 3) { json_free(events); return NULL; }
        region_sel_key = ordered[idx];
        (void)region_keys;
    }
    if (strcmp(region_sel_key, "cancel") == 0) { json_node_t *_r = json_new_object(); json_object_set(_r, "events", events); const json_node_t *_cm = json_obj_get(fx, "config_model"); json_object_set(_r, "config_model", _cm ? json_copy(_cm) : json_new_null()); char *_s = json_serialize(_r); json_free(_r); return _s; }
    const char *effective_base = strcmp(region_sel_key, "china") == 0
        ? "https://api.stepfun.com/step_plan/v1" : "https://api.stepfun.ai/step_plan/v1";
    {
        json_node_t *ev = json_new_array();
        json_array_append(ev, json_new_string("save_env"));
        json_array_append(ev, json_new_string("STEPFUN_BASE_URL"));
        json_array_append(ev, json_new_string(effective_base));
        json_array_append(events, ev);
    }
    const json_node_t *models = json_obj_get(fx, "provider_models");
    int have_models = models && models->type == JSON_ARRAY && json_array_count(models) > 0;
    if (!have_models) {
        models = json_obj_get(fx, "fetched_models");
        have_models = models && models->type == JSON_ARRAY && json_array_count(models) > 0;
    }
    const json_node_t *selected = NULL;
    json_node_t *wrap = NULL;
    if (have_models) {
        selected = json_obj_get(fx, "selected");
        msf_ev_prompt(events, selected);
    } else {
        const char *askv = msf_fx_str(fx, "ask_value");
        json_node_t *ev = json_new_array();
        json_array_append(ev, json_new_string("ask"));
        if (askv) json_array_append(ev, json_new_string(askv)); else json_array_append(ev, json_new_null());
        json_array_append(events, ev);
        wrap = askv ? json_new_string(askv) : json_new_null();
        selected = wrap;
    }
    msf_ev_finish(events, "stepfun", selected, effective_base, NULL, 0, 1);
    json_node_t *root = json_new_object();
    json_object_set(root, "events", events);
    const json_node_t *mcfg = json_obj_get(fx, "config_model");
    const char *sel_str = (selected && selected->type == JSON_STRING) ? selected->str_val : NULL;
    if (sel_str && *sel_str) {
        const json_node_t *ms = json_obj_get(fx, "model_section");
        json_object_set(root, "config_model", ms ? json_copy(ms) : json_new_null());
    } else {
        json_object_set(root, "config_model", mcfg ? json_copy(mcfg) : json_new_null());
    }
    if (wrap) json_free(wrap);
    char *ser = json_serialize(root);
    json_free(root);
    return ser;
}

char *msf_model_flow_vertex(const struct json_t *fx) {
    json_node_t *events = json_new_array();
    const json_node_t *ask_p = json_obj_get(fx, "ask_project");
    if (!ask_p || ask_p->type == JSON_NULL) return msf_render_events(events);
    const char *project_input = (ask_p->type == JSON_STRING) ? ask_p->str_val : "";
    const json_node_t *vcfg = json_obj_get(fx, "cfg_vertex");
    const char *current_project = "";
    const char *current_region = "global";
    char region_buf[256];
    if (vcfg && vcfg->type == JSON_OBJECT) {
        const char *cp = msf_fx_str(vcfg, "project_id");
        if (cp) current_project = cp;
        const char *cr = msf_fx_str(vcfg, "region");
        if (cr && *cr) {
            char *tr = strip_inplace(dupstr(cr));
            snprintf(region_buf, sizeof(region_buf), "%s", *tr ? tr : "global");
            free(tr);
            current_region = region_buf;
        }
    }
    const char *project_id = *project_input ? project_input : current_project;
    const json_node_t *ask_r = json_obj_get(fx, "ask_region");
    if (!ask_r || ask_r->type == JSON_NULL) { json_free(events); return msf_render_events(events); }
    const char *region_input = (ask_r->type == JSON_STRING) ? ask_r->str_val : "";
    const char *region = *region_input ? region_input : current_region;
    const json_node_t *selected = json_obj_get(fx, "selected");
    msf_ev_prompt(events, selected);
    const char *sel_str = (selected && selected->type == JSON_STRING) ? selected->str_val : NULL;
    if (sel_str && *sel_str) {
        json_node_t *ev = json_new_array();
        json_array_append(ev, json_new_string("finish"));
        json_array_append(ev, json_new_string("vertex"));
        json_array_append(ev, json_new_string(sel_str));
        json_array_append(ev, json_new_null());
        json_array_append(ev, json_new_null());
        json_array_append(ev, json_new_bool(1));
        json_array_append(ev, json_new_bool(1));
        json_array_append(events, ev);
        json_node_t *vc = json_new_object();
        json_object_set(vc, "project_id", json_new_string(project_id ? project_id : ""));
        json_object_set(vc, "region", json_new_string(region));
        json_node_t *ev2 = json_new_array();
        json_array_append(ev2, json_new_string("cfg_vertex"));
        json_array_append(ev2, vc);
        json_array_append(events, ev2);
    } else {
        json_node_t *ev = json_new_array();
        json_array_append(ev, json_new_string("finish_none"));
        json_array_append(ev, json_new_string("vertex"));
        json_array_append(events, ev);
    }
    return msf_render_events(events);
}
