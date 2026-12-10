/*
 * model_setup_flows_azure.c — C home for upstream Hermes hermes_cli/model_setup_flows_azure.py.
 * PoP: w26_modelsetup_cfaac9_mode_label @ hermes_cli/model_setup_flows_azure.py:_azure_mode_label
 * PoP: w26_modelsetup_cfaac9_current @ hermes_cli/model_setup_flows_azure.py:_azure_current
 * PoP: w26_modelsetup_cfaac9_pick_model @ hermes_cli/model_setup_flows_azure.py:_azure_pick_model
 * PoP: w26_modelsetup_cfaac9_transport @ hermes_cli/model_setup_flows_azure.py:_azure_detect_transport
 * PoP: w26_modelsetup_cfaac9_constants @ hermes_cli/model_setup_flows_azure.py:<module constants>
 *
 * The wizard walks endpoint, auth mode, credentials, transport and model.  Each
 * step is a decision over values this file owns; the prompts (``_ask``), the
 * ``.env`` read and the endpoint probe are seams whose answers arrive as fixed
 * inputs.  An empty answer means "take the default", which is the branch the
 * ported code has to get exactly right: the transport default comes from the
 * current api_mode, the picker's default from the current model or the first
 * discovered deployment.
 */
#include <ctype.h>
#include "slermes_py_helpers.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_w26_modelsetup_cfaac9.h"

static const char *const MODELSETUP_PROVIDER = "azure-foundry";
static const char *const MODELSETUP_API_KEY_ENV = "AZURE_FOUNDRY_API_KEY";
static const char *const MODELSETUP_CHAT_MODE = "chat_completions";
static const char *const MODELSETUP_MESSAGES_MODE = "anthropic_messages";
static const char *const MODELSETUP_HTTP_PREFIX = "http://";
static const char *const MODELSETUP_HTTPS_PREFIX = "https://";
static const int MODELSETUP_PICK_LIMIT = 30;

/* A string field, or NULL when absent / not a string. */
static char *trim_dup(const char *s) {
    if (!s) return (char *)calloc(1, 1);
    while (*s && isspace((unsigned char)*s)) s++;
    size_t n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1])) n--;
    char *o = (char *)malloc(n + 1);
    if (o) { memcpy(o, s, n); o[n] = '\0'; }
    return o;
}

static const char *az_str(const json_t *obj, const char *key) {
    const json_t *v = obj ? json_obj_get(obj, key) : NULL;
    if (!v || v->type != JSON_STRING) return NULL;
    return v->str_val;
}

/* str(obj.get(key) or default): a non-empty string as-is, a non-zero number as
 * Python prints it, anything falsy as the default. */
static char *az_or_default(const json_t *obj, const char *key, const char *def) {
    const json_t *v = obj ? json_obj_get(obj, key) : NULL;
    char buf[64];
    const char *src = def;
    char *out;
    if (v && v->type == JSON_STRING && v->str_val[0]) {
        src = v->str_val;
    } else if (v && v->type == JSON_NUMBER && v->num_val != 0.0) {
        snprintf(buf, sizeof(buf), "%.17g", v->num_val);
        src = buf;
    }
    out = (char *)malloc(strlen(src) + 1);
    if (out) strcpy(out, src);
    return out;
}

json_t *w26_modelsetup_cfaac9_mode_label(const char *mode) {
    if (mode && !strcmp(mode, MODELSETUP_CHAT_MODE)) return json_string("OpenAI-style");
    return json_string("Anthropic-style");
}

json_t *w26_modelsetup_cfaac9_current(const json_t *state) {
    const char *env_key = az_str(state, "env_key");
    const json_t *config = state ? json_obj_get(state, "config") : NULL;
    const json_t *model_cfg = (config && config->type == JSON_OBJECT) ? json_obj_get(config, "model") : NULL;
    json_t *out = json_object();
    char *base_url, *api_mode, *auth_mode;
    const json_t *entra = NULL;

    if (model_cfg && model_cfg->type == JSON_OBJECT && az_str(model_cfg, "provider") &&
        !strcmp(az_str(model_cfg, "provider"), MODELSETUP_PROVIDER)) {
        base_url = az_or_default(model_cfg, "base_url", "");
        api_mode = az_or_default(model_cfg, "api_mode", "");
        auth_mode = az_or_default(model_cfg, "auth_mode", "api_key");
        /* str(...).strip().lower() or "api_key" */
        {
            char *start = auth_mode, *end;
            size_t n;
            while (*start && isspace((unsigned char)*start)) start++;
            n = strlen(start);
            while (n > 0 && isspace((unsigned char)start[n - 1])) n--;
            memmove(auth_mode, start, n);
            auth_mode[n] = '\0';
            for (end = auth_mode; *end; end++) *end = (char)tolower((unsigned char)*end);
            if (!auth_mode[0]) {
                free(auth_mode);
                auth_mode = (char *)malloc(8);
                if (auth_mode) strcpy(auth_mode, "api_key");
            }
        }
        /* model_cfg.get("entra") or {} -- only a non-empty mapping survives */
        {
            const json_t *raw = json_obj_get(model_cfg, "entra");
            if (raw && raw->type == JSON_OBJECT && json_object_size(raw) > 0) entra = raw;
        }
    } else {
        base_url = az_or_default(NULL, "base_url", "");
        api_mode = az_or_default(NULL, "api_mode", "");
        auth_mode = az_or_default(NULL, "auth_mode", "api_key");
    }
    json_set(out, "base_url", json_string(base_url ? base_url : ""));
    json_set(out, "api_mode", json_string(api_mode ? api_mode : ""));
    json_set(out, "auth_mode", json_string(auth_mode ? auth_mode : "api_key"));
    json_set(out, "entra", entra ? json_copy(entra) : json_object());
    json_set(out, "api_key", json_string(env_key ? env_key : ""));
    free(base_url);
    free(api_mode);
    free(auth_mode);
    return out;
}

json_t *w26_modelsetup_cfaac9_pick_model(const json_t *state) {
    const json_t *models = state ? json_obj_get(state, "models") : NULL;
    const json_t *answer = state ? json_obj_get(state, "answer") : NULL;
    const char *current = az_str(state, "current");
    size_t count = (models && models->type == JSON_ARRAY) ? json_len(models) : 0;

    if (!answer || answer->type == JSON_NULL) return json_null();
    if (answer->type != JSON_STRING) return json_null();

    if (count == 0) {
        /* no deployments discovered: the typed name, else the current model */
        if (answer->str_val[0]) return json_string(answer->str_val);
        return json_string(current ? current : "");
    }
    if (!answer->str_val[0]) {
        const json_t *first = json_get(models, 0);
        if (current && current[0]) return json_string(current);
        if (first && first->type == JSON_STRING) return json_string(first->str_val);
        return json_null();
    }
    {
        const char *s = answer->str_val;
        size_t i, limit;
        int digits = 1;
        for (i = 0; s[i]; i++) {
            if (!isdigit((unsigned char)s[i])) { digits = 0; break; }
        }
        if (digits) {
            int pick = atoi(s);
            limit = count < (size_t)MODELSETUP_PICK_LIMIT ? count : (size_t)MODELSETUP_PICK_LIMIT;
            if (pick >= 1 && (size_t)pick <= limit) {
                const json_t *chosen = json_get(models, (size_t)(pick - 1));
                if (chosen && chosen->type == JSON_STRING) return json_string(chosen->str_val);
                return json_null();
            }
        }
    }
    return json_string(answer->str_val);
}

json_t *w26_modelsetup_cfaac9_transport(const json_t *state) {
    const json_t *detected = state ? json_obj_get(state, "detected") : NULL;
    const char *api_mode = az_str(detected, "api_mode");
    const json_t *models = detected ? json_obj_get(detected, "models") : NULL;
    const json_t *answer = state ? json_obj_get(state, "answer") : NULL;
    const char *current_mode = az_str(state, "current_api_mode");
    json_t *out;

    if (api_mode && api_mode[0]) {
        out = json_array();
        json_append(out, json_string(api_mode));
        json_append(out, models ? json_copy(models) : json_array());
        return out;
    }
    if (!answer || answer->type == JSON_NULL) return json_null();
    if (answer->type != JSON_STRING) return json_null();
    {
        const char *def = (current_mode && !strcmp(current_mode, MODELSETUP_MESSAGES_MODE)) ? "2" : "1";
        const char *chosen = answer->str_val[0] ? answer->str_val : def;
        out = json_array();
        json_append(out, json_string(strcmp(chosen, "2") == 0 ? MODELSETUP_MESSAGES_MODE : MODELSETUP_CHAT_MODE));
        json_append(out, models ? json_copy(models) : json_array());
        return out;
    }
}

json_t *w26_modelsetup_cfaac9_constants(void) {
    json_t *o = json_object();
    json_t *modes = json_array();
    json_t *auth = json_array();
    json_append(modes, json_string(MODELSETUP_CHAT_MODE));
    json_append(modes, json_string(MODELSETUP_MESSAGES_MODE));
    json_append(auth, json_string("api_key"));
    json_append(auth, json_string("entra_id"));
    json_set(o, "provider", json_string(MODELSETUP_PROVIDER));
    json_set(o, "api_key_env", json_string(MODELSETUP_API_KEY_ENV));
    json_set(o, "api_modes", modes);
    json_set(o, "auth_modes", auth);
    {
        json_t *http = json_array();
        json_append(http, json_string(MODELSETUP_HTTP_PREFIX));
        json_append(http, json_string(MODELSETUP_HTTPS_PREFIX));
        json_set(o, "http_prefix", http);
    }
    json_set(o, "pick_limit", json_number((double)MODELSETUP_PICK_LIMIT));
    return o;
}

static const char *msf_az_fx_str(const json_t *fx, const char *key) {
    const json_t *v = fx ? json_obj_get(fx, key) : NULL;
    return (v && v->type == JSON_STRING) ? v->str_val : NULL;
}

static int msf_az_fx_bool(const json_t *fx, const char *key, int def) {
    const json_t *v = fx ? json_obj_get(fx, key) : NULL;
    if (!v || v->type == JSON_NULL) return def;
    return v->type == JSON_BOOL ? (v->bool_val ? 1 : 0) : 1;
}

static void msf_az_ev_ask(json_t *events, const char *v) {
    json_t *ev = json_array();
    json_append(ev, json_string("ask"));
    if (v) json_append(ev, json_string(v)); else json_append(ev, json_null());
    json_append(events, ev);
}

static char *msf_az_rstrip_slash_dup(const char *s) {
    char *out = (char *)malloc(strlen(s ? s : "") + 1);
    if (!out) return NULL;
    strcpy(out, s ? s : "");
    size_t n = strlen(out);
    while (n > 0 && out[n - 1] == '/') out[--n] = '\0';
    return out;
}

static char *msf_az_render(json_t *events) {
    json_t *root = json_object();
    json_set(root, "events", events);
    char *ser = json_serialize(root);
    json_free(root);
    return ser;
}

char *msf_render_events(struct json_t *events);

char *msf_model_flow_azure_foundry(const struct json_t *fx) {
    json_t *events = json_array();
    if (!fx || fx->type != JSON_OBJECT) return msf_az_render(events);
    /* current state via the w26 port */
    json_t *cur_state = json_object();
    {
        const char *ek = msf_az_fx_str(fx, "env_api_key");
        json_set(cur_state, "env_key", json_string(ek ? ek : ""));
        const json_t *cfg = json_obj_get(fx, "config");
        json_set(cur_state, "config", cfg ? json_copy(cfg) : json_object());
    }
    json_t *cur = w26_modelsetup_cfaac9_current(cur_state);
    json_free(cur_state);
    const char *cur_base = az_str(cur, "base_url");
    const char *cur_mode = az_str(cur, "api_mode");
    const char *cur_auth = az_str(cur, "auth_mode");
    const char *cur_key = az_str(cur, "api_key");
    const json_t *cur_entra = json_obj_get(cur, "entra");

    const json_node_t *ask_endpoint_node = json_obj_get(fx, "ask_endpoint");
    const char *ask_endpoint = (ask_endpoint_node && ask_endpoint_node->type == JSON_STRING) ? ask_endpoint_node->str_val : NULL;
    msf_az_ev_ask(events, ask_endpoint);
    if (!ask_endpoint_node || ask_endpoint_node->type == JSON_NULL) { json_free(cur); return msf_az_render(events); }
    char *effective_url = msf_az_rstrip_slash_dup((ask_endpoint && *ask_endpoint) ? ask_endpoint : (cur_base ? cur_base : ""));
    if (!effective_url || !*effective_url) { free(effective_url); json_free(cur); return msf_az_render(events); }
    if (strncmp(effective_url, "http://", 7) != 0 && strncmp(effective_url, "https://", 8) != 0) {
        free(effective_url); json_free(cur); return msf_az_render(events);
    }
    const char *auth_default = (cur_auth && strcmp(cur_auth, "entra_id") == 0) ? "2" : "1";
    const json_node_t *ask_auth_node = json_obj_get(fx, "ask_auth");
    const char *ask_auth = (ask_auth_node && ask_auth_node->type == JSON_STRING) ? ask_auth_node->str_val : NULL;
    msf_az_ev_ask(events, ask_auth);
    if (!ask_auth_node || ask_auth_node->type == JSON_NULL) { free(effective_url); json_free(cur); return msf_az_render(events); }
    const char *auth_choice = (ask_auth && *ask_auth) ? ask_auth : auth_default;
    int use_entra = strcmp(auth_choice, "2") == 0;
    const char *effective_key = "";
    char *owned_key = NULL;
    const char *entra_scope_override = NULL;
    const json_t *entra_fx = json_obj_get(fx, "entra");
    if (use_entra) {
        int adapter_missing = entra_fx ? msf_az_fx_bool(entra_fx, "adapter_missing", 0) : 0;
        if (adapter_missing) {
            use_entra = 0;
        } else {
            const char *persisted = NULL;
            if (cur_entra && cur_entra->type == JSON_OBJECT) {
                const char *sv = az_str(cur_entra, "scope");
                if (sv) {
                    char *tr = (char *)malloc(strlen(sv) + 1);
                    strcpy(tr, sv);
                    char *s0 = tr;
                    while (*s0 && isspace((unsigned char)*s0)) s0++;
                    char *e0 = s0 + strlen(s0);
                    while (e0 > s0 && isspace((unsigned char)e0[-1])) *--e0 = '\0';
                    if (*s0) persisted = s0;
                }
            }
            const char *scope_default = entra_fx ? msf_az_fx_str(entra_fx, "scope_default") : NULL;
            entra_scope_override = persisted ? persisted : (scope_default ? scope_default : "https://ai.azure.com/.default");
            (void)entra_scope_override;
            int info_ok = entra_fx ? msf_az_fx_bool(entra_fx, "info_ok", 0) : 0;
            if (!info_ok) {
                const json_node_t *save_node = json_obj_get(fx, "entra_save");
                if (!save_node) save_node = entra_fx ? json_obj_get(entra_fx, "save_ask") : NULL;
                const char *save_ask = (save_node && save_node->type == JSON_STRING) ? save_node->str_val : NULL;
                msf_az_ev_ask(events, save_ask);
                if (!save_node || save_node->type == JSON_NULL) { free(effective_url); json_free(cur); return msf_az_render(events); }
                char low[64];
                size_t ll = save_ask ? strlen(save_ask) : 0;
                if (ll >= sizeof(low)) ll = sizeof(low) - 1;
                for (size_t i = 0; i < ll; i++) low[i] = (char)tolower((unsigned char)save_ask[i]);
                low[ll] = '\0';
                if (strcmp(low, "") != 0 && strcmp(low, "y") != 0 && strcmp(low, "yes") != 0) {
                    free(effective_url); json_free(cur); return msf_az_render(events);
                }
            }
        }
    }
    if (!use_entra) {
        const json_node_t *ak_node = json_obj_get(fx, "ask_api_key");
        const char *ask_api_key = (ak_node && ak_node->type == JSON_STRING) ? ak_node->str_val : NULL;
        msf_az_ev_ask(events, ask_api_key);
        if (!ak_node || ak_node->type == JSON_NULL) { free(effective_url); json_free(cur); return msf_az_render(events); }
        effective_key = (ask_api_key && *ask_api_key) ? ask_api_key : (cur_key ? cur_key : "");
        if (!effective_key || !*effective_key) { free(effective_url); json_free(cur); return msf_az_render(events); }
        owned_key = (char *)effective_key;
        (void)owned_key;
    }
    const json_t *detected = json_obj_get(fx, "detect");
    const char *det_api_mode = detected ? az_str(detected, "api_mode") : NULL;
    const json_t *det_models = detected ? json_obj_get(detected, "models") : NULL;
    const char *api_mode = NULL;
    json_t *models_node = NULL;
    char *owned_api_mode = NULL;
    if (det_api_mode && *det_api_mode) {
        api_mode = det_api_mode;
        models_node = det_models ? json_copy(det_models) : json_array();
    } else {
        const json_node_t *fmt_node = json_obj_get(fx, "ask_format");
        const char *ask_format = (fmt_node && fmt_node->type == JSON_STRING) ? fmt_node->str_val : NULL;
        msf_az_ev_ask(events, ask_format);
        if (!fmt_node || fmt_node->type == JSON_NULL) { free(effective_url); json_free(cur); return msf_az_render(events); }
        json_t *tstate = json_object();
        json_set(tstate, "detected", detected ? json_copy(detected) : json_object());
        json_set(tstate, "answer", json_copy(fmt_node));
        json_set(tstate, "current_api_mode", json_string(cur_mode ? cur_mode : ""));
        json_t *tr = w26_modelsetup_cfaac9_transport(tstate);
        json_free(tstate);
        if (!tr || tr->type == JSON_NULL) { if (tr) json_free(tr); free(effective_url); json_free(cur); return msf_az_render(events); }
        const json_t *am = json_get(tr, 0);
        owned_api_mode = (char *)malloc(strlen(am && am->type == JSON_STRING ? am->str_val : "") + 1);
        strcpy(owned_api_mode, (am && am->type == JSON_STRING) ? am->str_val : "");
        api_mode = owned_api_mode;
        const json_t *mm = json_get(tr, 1);
        models_node = mm ? json_copy(mm) : json_array();
        json_free(tr);
    }
    const json_node_t *pick_node = json_obj_get(fx, "ask_pick");
    const char *ask_pick = (pick_node && pick_node->type == JSON_STRING) ? pick_node->str_val : NULL;
    msf_az_ev_ask(events, ask_pick);
    {
        json_t *pstate = json_object();
        json_set(pstate, "models", models_node ? json_copy(models_node) : json_array());
        if (pick_node) json_set(pstate, "answer", json_copy(pick_node));
        else json_set(pstate, "answer", json_null());
        const char *cm = msf_az_fx_str(fx, "current_model");
        json_set(pstate, "current", json_string(cm ? cm : ""));
        json_t *picked = w26_modelsetup_cfaac9_pick_model(pstate);
        json_free(pstate);
        if (!picked || picked->type == JSON_NULL) {
            if (picked) json_free(picked);
            if (models_node) json_free(models_node);
            free(owned_api_mode); free(effective_url); json_free(cur);
            return msf_render_events(events);
        }
        const char *effective_model = (picked->type == JSON_STRING) ? picked->str_val : "";
        if (!effective_model || !*effective_model) {
            json_free(picked);
            if (models_node) json_free(models_node);
            free(owned_api_mode); free(effective_url); json_free(cur);
            return msf_render_events(events);
        }
        const json_node_t *ctx_node = json_obj_get(fx, "ctx_len");
        long ctx_len = (ctx_node && ctx_node->type == JSON_NUMBER) ? (long)ctx_node->num_val : 0;
        if (!use_entra) {
            json_t *ev = json_array();
            json_append(ev, json_string("save_env"));
            json_append(ev, json_string("AZURE_FOUNDRY_API_KEY"));
            json_append(ev, json_string(effective_key ? effective_key : ""));
            json_append(events, ev);
        }
        json_node_t *model = NULL;
        {
            const json_node_t *load_cfg = json_obj_get(fx, "load_cfg");
            const json_node_t *mn = load_cfg ? json_obj_get(load_cfg, "model") : NULL;
            if (mn && mn->type == JSON_OBJECT) model = json_copy(mn);
            else if (mn && mn->type == JSON_STRING && mn->str_val[0]) {
                model = json_object();
                json_set(model, "default", json_string(mn->str_val));
            } else model = json_object();
        }
        json_set(model, "provider", json_string("azure-foundry"));
        json_set(model, "base_url", json_string(effective_url));
        json_set(model, "api_mode", json_string(api_mode ? api_mode : ""));
        json_set(model, "default", json_string(effective_model));
        json_set(model, "auth_mode", json_string(use_entra ? "entra_id" : "api_key"));
        {
            json_t *ev = json_array();
            json_append(ev, json_string("clear_creds"));
            json_append(ev, json_bool(0));
            json_append(events, ev);
        }
        if (use_entra && entra_scope_override && *entra_scope_override) {
            const json_t *cur_entra2 = json_obj_get(cur, "entra");
            const char *persisted_scope = NULL;
            if (cur_entra2 && cur_entra2->type == JSON_OBJECT) persisted_scope = az_str(cur_entra2, "scope");
            char *ptr = persisted_scope ? trim_dup(persisted_scope) : NULL;
            if (ptr && *ptr) {
                json_t *en = json_object();
                json_set(en, "scope", json_string(ptr));
                json_set(model, "entra", en);
            } else {
                json_obj_del(model, "entra");
            }
            free(ptr);
        } else {
            json_obj_del(model, "entra");
        }
        if (ctx_len) json_set(model, "context_length", json_number((double)ctx_len));
        {
            json_t *ev = json_array();
            json_append(ev, json_string("commit"));
            json_append(ev, json_copy(model));
            json_append(events, ev);
        }
        json_free(picked);
        free(model);
    }
    {
        const char *vars[2] = {"OPENAI_BASE_URL", "OPENAI_API_KEY"};
        const char *vals[2];
        vals[0] = msf_az_fx_str(fx, "env_openai_base");
        vals[1] = msf_az_fx_str(fx, "env_openai_key");
        for (int i = 0; i < 2; i++) {
            if (vals[i] && *vals[i]) {
                json_t *ev = json_array();
                json_append(ev, json_string("save_env"));
                json_append(ev, json_string(vars[i]));
                json_append(ev, json_string(""));
                json_append(events, ev);
            }
        }
    }
    if (models_node) json_free(models_node);
    free(owned_api_mode);
    free(effective_url);
    json_free(cur);
    return msf_az_render(events);
}
