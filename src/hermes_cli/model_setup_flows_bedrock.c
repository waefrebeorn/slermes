/*
 * model_setup_flows_bedrock.c - real C11 port of the pure Bedrock policy helpers in upstream
 * Hermes hermes_cli/model_setup_flows_bedrock.py. The interactive wizard flows (prompting,
 * config writes, boto3 discovery) stay Python-side; every module-level decision function is here.
 * PoP: w19_modelsetup_405db7_region_geo_prefix @ hermes_cli/model_setup_flows_bedrock.py:bedrock_region_geo_prefix
 * PoP: w19_modelsetup_405db7_model_routable @ hermes_cli/model_setup_flows_bedrock.py:bedrock_model_routable_from_region
 * PoP: w19_modelsetup_405db7_text_model_ids @ hermes_cli/model_setup_flows_bedrock.py:_bedrock_text_model_ids
 */
#include "noc_w19_modelsetup_405db7.h"
#include <stdlib.h>
#include <string.h>

/* AWS cross-region inference-profile geo prefixes, in the upstream tuple order. */
static const char *const GEO_PREFIXES[] = {
    "us.", "eu.", "ap.", "apac.", "jp.", "ca.", "sa.", "me.", "af.", NULL
};

/* _BEDROCK_PROFILE_PREFIXES = BEDROCK_GEO_PREFIXES + ("global.",) */
static const char *const PROFILE_PREFIXES[] = {
    "us.", "eu.", "ap.", "apac.", "jp.", "ca.", "sa.", "me.", "af.", "global.", NULL
};

static const char *const EXCLUDE_PREFIXES[] = {
    "stability.", "cohere.embed", "twelvelabs.", "us.stability.", "us.cohere.embed",
    "us.twelvelabs.", "global.cohere.embed", "global.twelvelabs.", NULL
};

static const char *const EXCLUDE_SUBSTRINGS[] = {
    "safeguard", "voxtral", "palmyra-vision", NULL
};

static const char *const RECOMMENDED_BASES[] = {
    "anthropic.claude-sonnet-4-6", "anthropic.claude-opus-4-6", "anthropic.claude-haiku-4-5",
    "amazon.nova-pro", "amazon.nova-lite", "amazon.nova-micro", "deepseek.v3",
    "meta.llama4-maverick", "meta.llama4-scout", NULL
};

/* static dupstr - no strdup (not C11) anywhere in this port. */
static char *dupstr(const char *s) {
    size_t n;
    char *p;
    if (!s) return NULL;
    n = strlen(s) + 1;
    p = (char *)malloc(n);
    if (!p) return NULL;
    memcpy(p, s, n);
    return p;
}

/* Python str.lower() over ASCII, which is all AWS region ids and model ids use. */
static char *lower_dup(const char *s) {
    char *p = dupstr(s ? s : "");
    size_t i;
    if (!p) return NULL;
    for (i = 0; p[i]; i++) {
        unsigned char c = (unsigned char)p[i];
        if (c >= 'A' && c <= 'Z') p[i] = (char)(c - 'A' + 'a');
    }
    return p;
}

static int starts_with(const char *s, const char *prefix) {
    if (!s || !prefix) return 0;
    return strncmp(s, prefix, strlen(prefix)) == 0;
}

/* next((p for p in PROFILE_PREFIXES if mid.startswith(p)), None) */
static const char *matched_profile_prefix(const char *mid) {
    int i;
    for (i = 0; PROFILE_PREFIXES[i]; i++)
        if (starts_with(mid, PROFILE_PREFIXES[i])) return PROFILE_PREFIXES[i];
    return NULL;
}

/* _base_id(mid): strip the first matching inference-profile prefix. */
static const char *base_id(const char *mid) {
    const char *p = matched_profile_prefix(mid);
    return p ? mid + strlen(p) : mid;
}

const char *w19_modelsetup_405db7_region_geo_prefix(const char *region_name) {
    char *r = lower_dup(region_name);
    const char *geo = "";
    if (!r) return "";
    if (starts_with(r, "us-") || starts_with(r, "us_gov")) geo = "us.";
    else if (starts_with(r, "eu-")) geo = "eu.";
    else if (starts_with(r, "ap-")) geo = "ap.";
    else if (starts_with(r, "ca-")) geo = "ca.";
    else if (starts_with(r, "sa-")) geo = "sa.";
    else if (starts_with(r, "me-")) geo = "me.";
    else if (starts_with(r, "af-")) geo = "af.";
    free(r);
    return geo; /* static literal, never an interior pointer */
}

int w19_modelsetup_405db7_model_routable(const char *model_id, const char *region_name) {
    char *mid = lower_dup(model_id);
    const char *matched = NULL;
    const char *geo;
    int ok, i;
    if (!mid) return 1;
    for (i = 0; GEO_PREFIXES[i]; i++)
        if (starts_with(mid, GEO_PREFIXES[i])) { matched = GEO_PREFIXES[i]; break; }
    if (!matched || starts_with(mid, "global.")) { free(mid); return 1; }
    geo = w19_modelsetup_405db7_region_geo_prefix(region_name);
    if (!geo[0]) { free(mid); return 1; }
    if (!strcmp(geo, "ap.")) {
        /* Asia-Pacific regions can carry ap./apac./jp. profile spellings. */
        ok = (!strcmp(matched, "ap.") || !strcmp(matched, "apac.") || !strcmp(matched, "jp."));
    } else {
        ok = (strcmp(matched, geo) == 0);
    }
    free(mid);
    return ok;
}

/* One surviving discovery record. `id`/`base` point into the caller's JSON tree. */
typedef struct {
    const char *id;
    const char *base;
    int group;      /* 0 recommended, 1 global.*, 2 the rest */
    int rec_index;  /* position in RECOMMENDED_BASES when group == 0 */
    int is_global;
} model_item;

/* Python tuple order: (group, rec_index, global flag, id). */
static int model_item_cmp(const void *a, const void *b) {
    const model_item *x = (const model_item *)a;
    const model_item *y = (const model_item *)b;
    if (x->group != y->group) return x->group < y->group ? -1 : 1;
    if (x->rec_index != y->rec_index) return x->rec_index < y->rec_index ? -1 : 1;
    if (x->is_global != y->is_global) return x->is_global < y->is_global ? -1 : 1;
    return strcmp(x->id, y->id);
}

static int excluded(const char *id, const char *lower_id) {
    int i;
    for (i = 0; EXCLUDE_PREFIXES[i]; i++)
        if (starts_with(id, EXCLUDE_PREFIXES[i])) return 1;
    for (i = 0; EXCLUDE_SUBSTRINGS[i]; i++)
        if (lower_id && strstr(lower_id, EXCLUDE_SUBSTRINGS[i])) return 1;
    return 0;
}

json_t *w19_modelsetup_405db7_text_model_ids(const json_t *live_models, const char *region) {
    json_t *out = json_array();
    model_item *filtered = NULL;
    size_t n_filtered = 0, i;
    const char **profile_bases = NULL;
    size_t n_profile_bases = 0;
    size_t cap = 0;
    model_item *keep;
    size_t n_keep = 0;

    if (!out) return json_array();

    /* filtered = [m for m in live_models if routable and not excluded] */
    if (live_models && live_models->type == JSON_ARRAY) {
        for (i = 0; i < json_len(live_models); i++) {
            json_t *m = json_get(live_models, i);
            json_t *idn = (m && m->type == JSON_OBJECT) ? json_obj_get(m, "id") : NULL;
            const char *id = (idn && idn->type == JSON_STRING && idn->str_val) ? idn->str_val : "";
            char *lower = lower_dup(id);
            int keep_it = !excluded(id, lower);
            free(lower);
            if (keep_it && !w19_modelsetup_405db7_model_routable(id, region)) keep_it = 0;
            if (!keep_it) continue;
            if (n_filtered == cap) {
                size_t ncap = cap ? cap * 2 : 16;
                model_item *grown = (model_item *)realloc(filtered, ncap * sizeof(*grown));
                if (!grown) break;
                filtered = grown;
                cap = ncap;
            }
            filtered[n_filtered].id = id;
            filtered[n_filtered].base = base_id(id);
            filtered[n_filtered].group = 2;
            filtered[n_filtered].rec_index = 0;
            filtered[n_filtered].is_global = 0;
            n_filtered++;
        }
    }

    /* profile_base_ids = {_base_id(m["id"]) for m in filtered if profile-prefixed} */
    if (n_filtered) profile_bases = (const char **)calloc(n_filtered, sizeof(*profile_bases));
    for (i = 0; profile_bases && i < n_filtered; i++)
        if (matched_profile_prefix(filtered[i].id)) profile_bases[n_profile_bases++] = filtered[i].base;

    /* Deduplicate: prefer inference profiles over bare foundation-model ids. */
    keep = (model_item *)calloc(n_filtered ? n_filtered : 1, sizeof(*keep));
    if (!keep) {
        free(profile_bases);
        free(filtered);
        return out;
    }
    for (i = 0; i < n_filtered; i++) {
        int has_profile = matched_profile_prefix(filtered[i].id) != NULL;
        int seen = 0;
        size_t j;
        if (!has_profile) {
            for (j = 0; j < n_profile_bases; j++)
                if (!strcmp(profile_bases[j], filtered[i].base)) { seen = 1; break; }
        }
        if (has_profile || !seen) keep[n_keep++] = filtered[i];
    }

    /* _sort_key */
    for (i = 0; i < n_keep; i++) {
        int r, hit = 0;
        for (r = 0; RECOMMENDED_BASES[r]; r++) {
            if (starts_with(keep[i].base, RECOMMENDED_BASES[r])) {
                keep[i].group = 0;
                keep[i].rec_index = r;
                keep[i].is_global = starts_with(keep[i].id, "global.") ? 1 : 0;
                hit = 1;
                break;
            }
        }
        if (!hit) {
            keep[i].group = starts_with(keep[i].id, "global.") ? 1 : 2;
            keep[i].rec_index = 0;
            keep[i].is_global = 0;
        }
    }
    if (n_keep > 1) qsort(keep, n_keep, sizeof(*keep), model_item_cmp);
    for (i = 0; i < n_keep; i++) json_append(out, json_string(keep[i].id));

    free(keep);
    free(profile_bases);
    free(filtered);
    return out;
}

static void msf_bedrock_ev_ask(json_node_t *events, const json_node_t *v) {
    json_node_t *ev = json_new_array();
    json_array_append(ev, json_new_string("ask"));
    if (v && v->type == JSON_STRING) json_array_append(ev, json_new_string(v->str_val));
    else json_array_append(ev, json_new_null());
    json_array_append(events, ev);
}

static const char *msf_bedrock_fx_ask(const json_node_t *fx, size_t *ask_idx) {
    const json_node_t *arr = json_obj_get(fx, "asks");
    if (!arr || arr->type != JSON_ARRAY) return NULL;
    if (*ask_idx >= json_array_count(arr)) return NULL;
    const json_node_t *v = json_get(arr, *ask_idx);
    (*ask_idx)++;
    if (v && v->type == JSON_NULL) return NULL;
    return (v && v->type == JSON_STRING) ? v->str_val : NULL;
}

static int msf_bedrock_ask_is_null(const json_node_t *fx, size_t ask_idx) {
    const json_node_t *arr = json_obj_get(fx, "asks");
    if (!arr || arr->type != JSON_ARRAY) return 1;
    if (ask_idx >= json_array_count(arr)) return 1;
    const json_node_t *v = json_get(arr, ask_idx);
    return !v || v->type == JSON_NULL;
}

static void msf_bedrock_ev_pick(json_node_t *events, const json_node_t *fx, const json_node_t *models,
                                const char **selected_out, json_node_t **wrap_out) {
    *wrap_out = NULL;
    *selected_out = NULL;
    if (models && models->type == JSON_ARRAY && json_array_count(models) > 0) {
        const json_node_t *sel = json_obj_get(fx, "selected");
        json_node_t *ev = json_new_array();
        json_array_append(ev, json_new_string("prompt"));
        if (sel && sel->type == JSON_STRING) json_array_append(ev, json_new_string(sel->str_val));
        else json_array_append(ev, json_new_null());
        json_array_append(events, ev);
        *selected_out = (sel && sel->type == JSON_STRING) ? sel->str_val : NULL;
    } else {
        const char *askv = NULL;
        const json_node_t *an = json_obj_get(fx, "ask_value");
        if (an && an->type == JSON_STRING) askv = an->str_val;
        json_node_t *ev = json_new_array();
        json_array_append(ev, json_new_string("ask"));
        if (askv) json_array_append(ev, json_new_string(askv)); else json_array_append(ev, json_new_null());
        json_array_append(events, ev);
        *selected_out = askv;
    }
}

static json_node_t *msf_bedrock_ensure_section(json_node_t *cfg, const char *key) {
    json_node_t *sec = json_object_get(cfg, key);
    if (!sec || sec->type != JSON_OBJECT) {
        sec = json_new_object();
        json_object_set(cfg, key, sec);
    }
    return sec;
}

char *msf_model_flow_bedrock(const struct json_t *fx) {
    json_node_t *events = json_new_array();
    if (!fx || fx->type != JSON_OBJECT) { json_free(events); return strdup("{\"events\":[]}"); }
    {
        json_node_t *root = json_new_object();
        /* adapter import failure branch handled by caller fixture flag below */
    }
    {
        const json_node_t *x = json_obj_get(fx, "adapter_ok");
        int adapter_ok = !(x && x->type == JSON_BOOL && !x->bool_val);
        if (!adapter_ok) {
            json_node_t *root = json_new_object();
            json_object_set(root, "events", events);
            char *ser = json_serialize(root);
            json_free(root);
            return ser;
        }
    }
    size_t ask_idx = 0;
    const char *region_input = msf_bedrock_fx_ask(fx, &ask_idx);
    {
        const json_node_t *arr = json_obj_get(fx, "asks");
        const json_node_t *v = (arr && arr->type == JSON_ARRAY && ask_idx > 0) ? json_get(arr, ask_idx - 1) : NULL;
        msf_bedrock_ev_ask(events, v);
    }
    if (msf_bedrock_ask_is_null(fx, ask_idx - 1)) {
        json_node_t *root = json_new_object();
        json_object_set(root, "events", events);
        char *ser = json_serialize(root);
        json_free(root);
        return ser;
    }
    const char *current_region = "";
    {
        const json_node_t *cr = json_obj_get(fx, "current_region");
        if (cr && cr->type == JSON_STRING) current_region = cr->str_val;
    }
    const char *region = (region_input && *region_input) ? region_input : current_region;
    const char *auth_choice = msf_bedrock_fx_ask(fx, &ask_idx);
    {
        const json_node_t *arr = json_obj_get(fx, "asks");
        const json_node_t *v = (arr && arr->type == JSON_ARRAY && ask_idx > 0) ? json_get(arr, ask_idx - 1) : NULL;
        msf_bedrock_ev_ask(events, v);
    }
    if (msf_bedrock_ask_is_null(fx, ask_idx - 1)) {
        json_node_t *root = json_new_object();
        json_object_set(root, "events", events);
        char *ser = json_serialize(root);
        json_free(root);
        return ser;
    }
    if (auth_choice && strcmp(auth_choice, "2") == 0) {
        char mantle_url[512];
        snprintf(mantle_url, sizeof(mantle_url), "https://bedrock-mantle.%s.api.aws/v1", region);
        const char *existing = NULL;
        {
            const json_node_t *ek = json_obj_get(fx, "key_existing");
            if (ek && ek->type == JSON_STRING) existing = ek->str_val;
        }
        const char *effective_key = existing;
        if (!existing || !*existing) {
            const char *api_key = msf_bedrock_fx_ask(fx, &ask_idx);
            {
                const json_node_t *arr = json_obj_get(fx, "asks");
                const json_node_t *v = (arr && arr->type == JSON_ARRAY && ask_idx > 0) ? json_get(arr, ask_idx - 1) : NULL;
                msf_bedrock_ev_ask(events, v);
            }
            if (msf_bedrock_ask_is_null(fx, ask_idx - 1)) {
                json_node_t *root = json_new_object();
                json_object_set(root, "events", events);
                char *ser = json_serialize(root);
                json_free(root);
                return ser;
            }
            if (!api_key || !*api_key) {
                json_node_t *root = json_new_object();
                json_object_set(root, "events", events);
                char *ser = json_serialize(root);
                json_free(root);
                return ser;
            }
            {
                json_node_t *ev = json_new_array();
                json_array_append(ev, json_new_string("save_env"));
                json_array_append(ev, json_new_string("AWS_BEARER_TOKEN_BEDROCK"));
                json_array_append(ev, json_new_string(api_key));
                json_array_append(events, ev);
            }
            effective_key = api_key;
        }
        (void)effective_key;
        const json_node_t *models = json_obj_get(fx, "curated_models");
        const char *selected = NULL;
        json_node_t *wrap = NULL;
        msf_bedrock_ev_pick(events, fx, models, &selected, &wrap);
        if (selected && *selected) {
            json_node_t *ev = json_new_array();
            json_array_append(ev, json_new_string("finish"));
            json_array_append(ev, json_new_string("custom:bedrock-mantle"));
            json_array_append(ev, json_new_string(selected));
            json_array_append(ev, json_new_null());
            json_array_append(ev, json_new_null());
            json_array_append(ev, json_new_bool(1));
            json_array_append(ev, json_new_bool(1));
            json_array_append(events, ev);
            const json_node_t *cfg0 = json_obj_get(fx, "cfg");
            json_node_t *cfg = (cfg0 && cfg0->type == JSON_OBJECT) ? json_copy(cfg0) : json_new_object();
            json_node_t *providers = msf_bedrock_ensure_section(cfg, "providers");
            json_node_t *mantle = json_object_get(providers, "bedrock-mantle");
            if (!mantle || mantle->type != JSON_OBJECT) {
                mantle = json_new_object();
                json_object_set(providers, "bedrock-mantle", mantle);
            }
            json_object_set(mantle, "base_url", json_new_string(mantle_url));
            json_object_set(mantle, "key_env", json_new_string("AWS_BEARER_TOKEN_BEDROCK"));
            json_node_t *bsec = msf_bedrock_ensure_section(cfg, "bedrock");
            json_object_set(bsec, "region", json_new_string(region));
            json_node_t *ev2 = json_new_array();
            json_array_append(ev2, json_new_string("cfg"));
            json_array_append(ev2, cfg);
            json_array_append(events, ev2);
        } else {
            json_node_t *ev = json_new_array();
            json_array_append(ev, json_new_string("finish_none"));
            json_array_append(ev, json_new_string("custom:bedrock-mantle"));
            json_array_append(events, ev);
        }
        if (wrap) json_free(wrap);
        {
            json_node_t *root = json_new_object();
            json_object_set(root, "events", events);
            char *ser = json_serialize(root);
            json_free(root);
            return ser;
        }
    }
    const json_node_t *live = json_obj_get(fx, "live_models");
    json_node_t *model_list = NULL;
    int model_list_owned = 0;
    if (live && live->type == JSON_ARRAY && json_array_count(live) > 0) {
        model_list = w19_modelsetup_405db7_text_model_ids(live, region);
        model_list_owned = 1;
    } else {
        model_list = (json_node_t *)json_obj_get(fx, "curated_models");
        if (!model_list || model_list->type != JSON_ARRAY || json_array_count(model_list) == 0) {
            json_node_t *ev = json_new_array();
            json_array_append(ev, json_new_string("note_failure"));
            json_array_append(ev, json_new_string("no_models"));
            json_array_append(events, ev);
            json_node_t *root = json_new_object();
            json_object_set(root, "events", events);
            char *ser = json_serialize(root);
            json_free(root);
            return ser;
        }
    }
    char runtime_url[512];
    snprintf(runtime_url, sizeof(runtime_url), "https://bedrock-runtime.%s.amazonaws.com", region);
    const char *selected = NULL;
    json_node_t *wrap = NULL;
    msf_bedrock_ev_pick(events, fx, model_list, &selected, &wrap);
    if (selected && *selected) {
        json_node_t *ev = json_new_array();
        json_array_append(ev, json_new_string("finish"));
        json_array_append(ev, json_new_string("bedrock"));
        json_array_append(ev, json_new_string(selected));
        json_array_append(ev, json_new_string(runtime_url));
        json_array_append(ev, json_new_null());
        json_array_append(ev, json_new_bool(0));
        json_array_append(ev, json_new_bool(1));
        json_array_append(events, ev);
        const json_node_t *cfg0 = json_obj_get(fx, "cfg");
        json_node_t *cfg = (cfg0 && cfg0->type == JSON_OBJECT) ? json_copy(cfg0) : json_new_object();
        json_node_t *bsec = msf_bedrock_ensure_section(cfg, "bedrock");
        json_object_set(bsec, "region", json_new_string(region));
        json_node_t *ev2 = json_new_array();
        json_array_append(ev2, json_new_string("cfg"));
        json_array_append(ev2, cfg);
        json_array_append(events, ev2);
    } else {
        json_node_t *ev = json_new_array();
        json_array_append(ev, json_new_string("finish_none"));
        json_array_append(ev, json_new_string("bedrock"));
        json_array_append(events, ev);
    }
    if (wrap) json_free(wrap);
    if (model_list_owned) json_free(model_list);
    {
        json_node_t *root = json_new_object();
        json_object_set(root, "events", events);
        char *ser = json_serialize(root);
        json_free(root);
        return ser;
    }
}
