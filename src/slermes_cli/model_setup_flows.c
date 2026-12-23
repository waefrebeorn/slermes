/*
 * model_setup_flows.c - C home for upstream Slermes slermes_cli/model_setup_flows.py.
 * PoP: w16_modelsetup_5e0304_nous_login_args @ slermes_cli/model_setup_flows.py:_nous_login_args
 * PoP: w16_modelsetup_5e0304_select_zai_endpoint @ slermes_cli/model_setup_flows.py:_select_zai_endpoint
 *
 * Faithful ports of two pure helpers: the Nous login-argument normaliser and
 * the Z.AI endpoint picker's pure selection logic. Interactive prompting and
 * I/O are injected by the caller (fixture) rather than performed here.
 */
#include "slermes_json.h"
#include "slermes_py_helpers.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_w16_modelsetup_5e0304.h"

static char *dupstr(const char *s) { return slermes_strdup_or_empty(s); }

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

/* (label, url) pairs from slermes_cli.auth.ZAI_ENDPOINTS, in declared order. */
static const char *const ZAI_LABELS[4] = {
    "Global (Coding Plan)", "China (Coding Plan)", "Global", "China"
};
/* ORDER IS THE CONTRACT: auth_zai_kimi.ZAI_ENDPOINTS lists the Coding Plan endpoints FIRST
 * ("one key authenticates on both, and the generic endpoint bills the wallet even while plan
 * quota remains"), then Global before China. A stale list that put the generic endpoints first
 * made choice=1 resolve to the plain cn endpoint instead of coding-cn. */
static const char *const ZAI_URLS[4] = {
    "https://api.z.ai/api/coding/paas/v4",
    "https://open.bigmodel.cn/api/coding/paas/v4",
    "https://api.z.ai/api/paas/v4",
    "https://open.bigmodel.cn/api/paas/v4"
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

char *msf_render_events(json_node_t *events) {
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
    const char *base_url = "https://cli-chat-proxy.grok.com/v1";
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

static void msf_ev_simple(json_node_t *events, const char *tag) {
    json_node_t *ev = json_new_array();
    json_array_append(ev, json_new_string(tag));
    json_array_append(events, ev);
}

char *msf_model_flow_minimax_oauth(const struct json_t *fx) {
    json_node_t *events = json_new_array();
    const char *token = msf_fx_str(fx, "state_token");
    if (!token || !*token) {
        json_node_t *ev = json_new_array();
        json_array_append(ev, json_new_string("login"));
        json_array_append(ev, json_new_string("minimax-oauth"));
        json_array_append(events, ev);
        if (!msf_fx_bool(fx, "login_ok", 0)) return msf_render_events(events);
    }
    if (!msf_fx_bool(fx, "creds_ok", 0)) {
        json_node_t *ev = json_new_array();
        json_array_append(ev, json_new_string("note_failure"));
        json_array_append(ev, json_new_string("auth"));
        json_array_append(events, ev);
        return msf_render_events(events);
    }
    const json_node_t *selected = json_obj_get(fx, "selected");
    msf_ev_prompt(events, selected);
    msf_ev_activate(events, "minimax-oauth", selected, msf_fx_str(fx, "creds_base"));
    return msf_render_events(events);
}

char *msf_model_flow_nous(const struct json_t *fx) {
    json_node_t *events = json_new_array();
    const char *token = msf_fx_str(fx, "access_token");
    int has_token = token && *token;
    if (!has_token || msf_fx_bool(fx, "guest_no_free", 0)) {
        json_node_t *ev = json_new_array();
        json_array_append(ev, json_new_string("login"));
        json_array_append(ev, json_new_string("nous"));
        json_array_append(events, ev);
        if (!msf_fx_bool(fx, "login_ok", 0)) return msf_render_events(events);
        msf_ev_simple(events, "gateway_offer");
        return msf_render_events(events);
    }
    const json_node_t *curated = json_obj_get(fx, "curated_models");
    if (!curated || curated->type != JSON_ARRAY || json_array_count(curated) == 0)
        return msf_render_events(events);
    if (!msf_fx_bool(fx, "creds_verified", 0)) return msf_render_events(events);
    const json_node_t *catalog = json_obj_get(fx, "catalog");
    if (!catalog || catalog->type == JSON_NULL) return msf_render_events(events);
    const json_node_t *selected = json_obj_get(fx, "selected");
    msf_ev_prompt(events, selected);
    const char *sel = (selected && selected->type == JSON_STRING) ? selected->str_val : NULL;
    if (!sel || !*sel) return msf_render_events(events);
    {
        json_node_t *ev = json_new_array();
        json_array_append(ev, json_new_string("persist_nous"));
        json_array_append(ev, json_new_string(sel));
        const char *cb = msf_fx_str(fx, "creds_base");
        const char *ck = msf_fx_str(fx, "creds_key");
        json_array_append(ev, json_new_string(cb ? cb : ""));
        json_array_append(ev, json_new_string(ck ? ck : ""));
        json_array_append(events, ev);
    }
    msf_ev_simple(events, "gateway_offer");
    return msf_render_events(events);
}

static int msf_slot_clean(const json_node_t *slot, char *prov, size_t pcap, char *model, size_t mcap) {
    if (!slot || slot->type != JSON_OBJECT) return 0;
    const json_node_t *pv = json_object_get(slot, "provider");
    const json_node_t *mv = json_object_get(slot, "model");
    char pbuf[256], mbuf[256];
    const char *ps = NULL, *ms = NULL;
    if (pv && pv->type == JSON_STRING) ps = pv->str_val;
    else if (pv && pv->type == JSON_NUMBER) { char *s = json_serialize((json_node_t *)pv); snprintf(pbuf, sizeof(pbuf), "%s", s ? s : ""); free(s); ps = pbuf; }
    else if (pv && pv->type == JSON_BOOL) ps = pv->bool_val ? "True" : "False";
    if (mv && mv->type == JSON_STRING) ms = mv->str_val;
    else if (mv && mv->type == JSON_NUMBER) { char *s = json_serialize((json_node_t *)mv); snprintf(mbuf, sizeof(mbuf), "%s", s ? s : ""); free(s); ms = mbuf; }
    else if (mv && mv->type == JSON_BOOL) ms = mv->bool_val ? "True" : "False";
    if (!ps) ps = "";
    if (!ms) ms = "";
    char *pt = strip_inplace(dupstr(ps));
    char *mt = strip_inplace(dupstr(ms));
    int ok = *pt && *mt;
    if (ok) {
        char low[256];
        size_t ll = strlen(pt);
        if (ll >= sizeof(low)) ll = sizeof(low) - 1;
        for (size_t i = 0; i < ll; i++) low[i] = (char)tolower((unsigned char)pt[i]);
        low[ll] = '\0';
        if (strcmp(low, "moa") == 0) ok = 0;
    }
    if (ok) { snprintf(prov, pcap, "%s", pt); snprintf(model, mcap, "%s", mt); }
    free(pt); free(mt);
    return ok;
}

static const char *const MSF_DEFAULT_REF_PROVIDERS[] = {"openai-codex", "openrouter"};
static const char *const MSF_DEFAULT_REF_MODELS[] = {"gpt-6.1-sol", "deepseek/deepseek-v4-pro"};
#define MSF_DEFAULT_REF_COUNT (sizeof(MSF_DEFAULT_REF_PROVIDERS) / sizeof(MSF_DEFAULT_REF_PROVIDERS[0]))

static int msf_preset_refs(const json_node_t *preset, char *agg_prov, size_t pcap, char *agg_model, size_t mcap, long *ref_count) {
    /* aggregator */
    const json_node_t *agg = json_object_get(preset, "aggregator");
    char ap[256], am[256];
    if (agg && msf_slot_clean(agg, ap, sizeof(ap), am, sizeof(am))) {
        snprintf(agg_prov, pcap, "%s", ap);
        snprintf(agg_model, mcap, "%s", am);
    } else {
        snprintf(agg_prov, pcap, "openrouter");
        snprintf(agg_model, mcap, "anthropic/claude-opus-4.8");
    }
    /* reference_models slots */
    const json_node_t *raw_refs = json_object_get(preset, "reference_models");
    json_node_t *parsed_refs = NULL;
    const json_node_t *arr = raw_refs;
    if (raw_refs && raw_refs->type == JSON_STRING) {
        char *err = NULL;
        parsed_refs = json_parse(json_string_value(raw_refs), &err);
        free(err);
        arr = parsed_refs;
        if (!arr || arr->type != JSON_ARRAY) {
            if (arr && arr->type == JSON_OBJECT) {
                char pp[256], mm[256];
                long cnt = msf_slot_clean(arr, pp, sizeof(pp), mm, sizeof(mm)) ? 1 : 0;
                *ref_count = cnt ? cnt : (long)MSF_DEFAULT_REF_COUNT;
                if (parsed_refs) json_free(parsed_refs);
                return 1;
            }
            if (parsed_refs) json_free(parsed_refs);
            *ref_count = (long)MSF_DEFAULT_REF_COUNT;
            return 1;
        }
    }
    long cnt = 0;
    if (arr && arr->type == JSON_ARRAY) {
        size_t n = json_array_count(arr);
        for (size_t i = 0; i < n; i++) {
            char pp[256], mm[256];
            if (msf_slot_clean(json_get(arr, i), pp, sizeof(pp), mm, sizeof(mm))) cnt++;
        }
    } else if (arr && arr->type == JSON_OBJECT) {
        char pp[256], mm[256];
        if (msf_slot_clean(arr, pp, sizeof(pp), mm, sizeof(mm))) cnt = 1;
    }
    if (parsed_refs) json_free(parsed_refs);
    *ref_count = cnt ? cnt : (long)MSF_DEFAULT_REF_COUNT;
    (void)MSF_DEFAULT_REF_PROVIDERS; (void)MSF_DEFAULT_REF_MODELS;
    return 1;
}

char *msf_model_flow_moa(const struct json_t *fx) {
    json_node_t *events = json_new_array();
    const json_node_t *cfg = json_obj_get(fx, "config");
    const json_node_t *raw = (cfg && cfg->type == JSON_OBJECT) ? json_object_get(cfg, "moa") : NULL;
    if (!raw || raw->type != JSON_OBJECT) raw = NULL;
    /* normalized presets: name -> (agg_prov, agg_model, ref_count), insertion order */
    char names[32][256];
    char aggps[32][256];
    char aggms[32][256];
    long refcs[32];
    size_t npresets = 0;
    const json_node_t *presets_raw = raw ? json_object_get(raw, "presets") : NULL;
    if (presets_raw && presets_raw->type == JSON_OBJECT) {
        for (size_t i = 0; i < presets_raw->c.count && npresets < 32; i++) {
            char *clean_name = strip_inplace(dupstr(presets_raw->c.keys[i]));
            if (!*clean_name) { free(clean_name); continue; }
            snprintf(names[npresets], sizeof(names[npresets]), "%s", clean_name);
            free(clean_name);
            msf_preset_refs(presets_raw->c.items[i], aggps[npresets], sizeof(aggps[npresets]), aggms[npresets], sizeof(aggms[npresets]), &refcs[npresets]);
            npresets++;
        }
    }
    if (npresets == 0) {
        snprintf(names[0], sizeof(names[0]), "default");
        json_node_t empty_obj;
        (void)empty_obj;
        const json_node_t *src_preset = raw ? raw : NULL;
        char ap[256], am[256];
        long rc = 0;
        if (src_preset) msf_preset_refs(src_preset, ap, sizeof(ap), am, sizeof(am), &rc);
        else { snprintf(ap, sizeof(ap), "openrouter"); snprintf(am, sizeof(am), "anthropic/claude-opus-4.8"); rc = (long)MSF_DEFAULT_REF_COUNT; }
        snprintf(aggps[0], sizeof(aggps[0]), "%s", ap);
        snprintf(aggms[0], sizeof(aggms[0]), "%s", am);
        refcs[0] = rc;
        npresets = 1;
    }
    char default_name[256];
    const char *draw = raw ? msf_fx_str(raw, "default_preset") : NULL;
    char *dtr = strip_inplace(dupstr(draw ? draw : ""));
    snprintf(default_name, sizeof(default_name), "%s", dtr);
    free(dtr);
    int default_idx = -1;
    for (size_t i = 0; i < npresets; i++) if (strcmp(names[i], default_name) == 0) { default_idx = (int)i; break; }
    if (default_idx < 0) { snprintf(default_name, sizeof(default_name), "%s", names[0]); default_idx = 0; }
    json_node_t *rows = json_new_array();
    for (size_t i = 0; i < npresets; i++) {
        char row[1024];
        const char *suffix = strcmp(names[i], default_name) == 0 ? "  \xe2\x86\x90 default" : "";
        snprintf(row, sizeof(row), "%s  (acting: %s:%s, %ld refs)%s", names[i], aggps[i], aggms[i], refcs[i], suffix);
        json_array_append(rows, json_new_string(row));
    }
    long idx;
    const json_node_t *curses_node = json_obj_get(fx, "curses_idx");
    {
        json_node_t *ev = json_new_array();
        json_array_append(ev, json_new_string("curses"));
        if (curses_node && curses_node->type == JSON_NUMBER) json_array_append(ev, curses_node->int_lit ? json_number_int(curses_node->num_val) : json_new_number(curses_node->num_val));
        else json_array_append(ev, json_new_null());
        json_array_append(events, ev);
    }
    if (!curses_node || curses_node->type == JSON_NULL) {
        json_node_t *ev = json_new_array();
        json_array_append(ev, json_new_string("rows"));
        json_array_append(ev, json_copy(rows));
        json_array_append(events, ev);
        const char *askv = msf_fx_str(fx, "ask_raw");
        json_node_t *aev = json_new_array();
        json_array_append(aev, json_new_string("ask"));
        if (askv) json_array_append(aev, json_new_string(askv)); else json_array_append(aev, json_new_null());
        json_array_append(events, aev);
        if (!askv) { json_free(rows); return msf_render_events(events); }
        char *tr = strip_inplace(dupstr(askv));
        if (!*tr) idx = default_idx;
        else {
            char *endp = NULL;
            long v = strtol(tr, &endp, 10);
            if (endp == tr || *endp != '\0') { free(tr); json_free(rows); return msf_render_events(events); }
            idx = v - 1;
            if (idx < 0) idx = 0;
            if (idx > (long)npresets - 1) idx = (long)npresets - 1;
        }
        free(tr);
    } else {
        idx = (long)curses_node->num_val;
        if (idx < 0) { json_free(rows); return msf_render_events(events); }
    }
    json_free(rows);
    if (idx < 0 || idx >= (long)npresets) { json_free(events); return NULL; }
    const char *selected_name = names[idx];
    const json_node_t *load_cfg = json_obj_get(fx, "load_cfg");
    json_node_t *model = NULL;
    json_node_t *model_section = NULL;
    if (load_cfg && load_cfg->type == JSON_OBJECT) {
        const json_node_t *mn = json_object_get(load_cfg, "model");
        if (mn && mn->type == JSON_OBJECT) model_section = json_copy(mn);
        else if (mn && mn->type == JSON_STRING && *json_string_value(mn)) {
            char *tr = strip_inplace(dupstr(json_string_value(mn)));
            model_section = json_new_object();
            json_object_set(model_section, "default", json_new_string(tr));
            free(tr);
        }
    }
    if (!model_section) model_section = json_new_object();
    model = model_section;
    json_object_set(model, "default", json_new_string(selected_name));
    json_object_set(model, "provider", json_new_string("moa"));
    json_object_set(model, "base_url", json_new_null());
    {
        json_node_t *ev = json_new_array();
        json_array_append(ev, json_new_string("clear_creds"));
        json_array_append(events, ev);
    }
    {
        json_node_t *mv = json_object_get(model, "base_url");
        if (mv && mv->type == JSON_NULL) json_obj_del(model, "base_url");
    }
    {
        json_node_t *ev = json_new_array();
        json_array_append(ev, json_new_string("commit"));
        json_array_append(ev, json_copy(model));
        json_array_append(events, ev);
    }
    {
        json_node_t *ev = json_new_array();
        json_array_append(ev, json_new_string("save_choice"));
        json_array_append(ev, json_new_string(selected_name));
        json_array_append(events, ev);
    }
    json_free(model_section);
    return msf_render_events(events);
}

char *msf_model_flow_anthropic(const struct json_t *fx) {
    json_node_t *events = json_new_array();
    const char *existing = msf_fx_str(fx, "existing_key");
    int has_existing = existing && *existing;
    int cc_available = msf_fx_bool(fx, "cc_present", 0) && msf_fx_bool(fx, "cc_valid", 0);
    int stale_oauth = has_existing && msf_fx_bool(fx, "is_oauth", 0) && !cc_available;
    int has_creds = (has_existing && !stale_oauth) || cc_available;
    int needs_auth = !has_creds;
    if (has_creds) {
        const char *choice = msf_fx_str(fx, "choice");
        if (!choice) choice = "use";
        json_node_t *ev = json_new_array();
        json_array_append(ev, json_new_string("choice"));
        json_array_append(ev, json_new_string(choice));
        json_array_append(events, ev);
        if (strcmp(choice, "reauth") == 0) needs_auth = 1;
        else if (strcmp(choice, "cancel") == 0) return msf_render_events(events);
    }
    if (needs_auth) {
        msf_ev_simple(events, "authenticate");
        if (!msf_fx_bool(fx, "auth_ok", 0)) return msf_render_events(events);
    }
    const json_node_t *models = json_obj_get(fx, "models");
    json_node_t *wrap = NULL;
    const json_node_t *selected = NULL;
    if (models && models->type == JSON_ARRAY && json_array_count(models) > 0) {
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
    msf_ev_finish(events, "anthropic", selected, NULL, NULL, 1, 1);
    if (wrap) json_free(wrap);
    return msf_render_events(events);
}
