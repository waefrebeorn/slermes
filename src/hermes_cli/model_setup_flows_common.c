/*
 * model_setup_flows_common.c — C home for upstream Hermes hermes_cli/model_setup_flows_common.py.
 * PoP: msf_prompt_auth_credentials_choice @ hermes_cli/model_setup_flows_common.py:_prompt_auth_credentials_choice
 * PoP: msf_oauth_gate @ hermes_cli/model_setup_flows_common.py:_oauth_gate
 *
 * Interactive prompting is injected by the caller (fixture): the curses
 * index and the numbered-prompt answer arrive as parameters, exactly like
 * the w16 zai port's injected picker result.
 */
#include "hermes_json.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

const char *msf_prompt_auth_credentials_choice(long curses_idx, const char *ask_raw) {
    static const char *names[] = {"use", "reauth", "cancel"};
    if (curses_idx >= 0) {
        if (curses_idx > 2) return NULL;
        return names[curses_idx];
    }
    if (ask_raw && strcmp(ask_raw, "2") == 0) return "reauth";
    if (ask_raw && strcmp(ask_raw, "3") == 0) return "cancel";
    return "use";
}

static void msf_ev_push(json_node_t *events, json_node_t *ev) {
    json_array_append(events, ev);
}

/* Returns 1 proceed, 0 stop, -1 index error. Appends login/choice events. */
int msf_oauth_gate(json_node_t *events, int logged_in, int login_ok,
                   long curses_idx, const char *ask_raw,
                   int has_recheck, int recheck_ok,
                   const char *label) {
    if (!logged_in) {
        json_node_t *ev = json_new_array();
        json_array_append(ev, json_new_string("login"));
        json_array_append(ev, json_new_string(label));
        msf_ev_push(events, ev);
        return login_ok ? 1 : 0;
    }
    const char *choice = msf_prompt_auth_credentials_choice(curses_idx, ask_raw);
    if (!choice) return -1;
    {
        json_node_t *ev = json_new_array();
        json_array_append(ev, json_new_string("choice"));
        json_array_append(ev, json_new_string(choice));
        msf_ev_push(events, ev);
    }
    if (strcmp(choice, "cancel") == 0) return 0;
    if (strcmp(choice, "reauth") == 0) {
        json_node_t *ev = json_new_array();
        json_array_append(ev, json_new_string("login"));
        json_array_append(ev, json_new_string(label));
        json_array_append(ev, json_new_string("force"));
        msf_ev_push(events, ev);
        if (!login_ok) return 0;
        if (has_recheck && !recheck_ok) return 0;
    }
    return 1;
}

/* PoP: msf_prune_replaced_custom @ hermes_cli/model_setup_flows_common.py:_prune_replaced_custom_model_config_credentials
 * Seams arrive in fx: candidates (pool keys), pools (credential pools),
 * pool_prefix (the upstream CUSTOM_POOL_PREFIX constant, scripted so no
 * literal is duplicated here beyond the seam name). Events mirror the
 * reference call order: candidates, read_pool, write_pool per prune. */
static const char *msf_pr_fx_str(const json_node_t *fx, const char *key) {
    const json_node_t *v = fx ? json_obj_get(fx, key) : NULL;
    return (v && v->type == JSON_STRING && v->str_val) ? v->str_val : "";
}

static char *msf_pr_trimlower(const char *s) {
    const char *b = s;
    size_t n, i;
    char *out;
    while (*b && isspace((unsigned char)*b)) b++;
    n = strlen(b);
    while (n > 0 && isspace((unsigned char)b[n - 1])) n--;
    out = (char *)malloc(n + 1);
    if (!out) return NULL;
    for (i = 0; i < n; i++) out[i] = (char)tolower((unsigned char)b[i]);
    out[n] = '\0';
    return out;
}

static char *msf_pr_key_str(const json_node_t *v) {
    char buf[64];
    if (!v) return msf_pr_trimlower("None");
    if (v->type == JSON_STRING) return msf_pr_trimlower(v->str_val ? v->str_val : "");
    if (v->type == JSON_BOOL) return msf_pr_trimlower(v->bool_val ? "True" : "False");
    if (v->type == JSON_NUMBER) {
        long long iv = (long long)v->num_val;
        if ((double)iv == v->num_val) snprintf(buf, sizeof(buf), "%lld", iv);
        else snprintf(buf, sizeof(buf), "%g", v->num_val);
        return msf_pr_trimlower(buf);
    }
    return msf_pr_trimlower("None");
}

static int msf_pr_truthy(const json_node_t *v) {
    if (!v) return 0;
    if (v->type == JSON_NULL) return 0;
    if (v->type == JSON_BOOL) return v->bool_val ? 1 : 0;
    if (v->type == JSON_NUMBER) return v->num_val != 0;
    if (v->type == JSON_STRING) return v->str_val && v->str_val[0] != '\0';
    if (v->type == JSON_ARRAY) return json_array_count(v) > 0;
    if (v->type == JSON_OBJECT) return v->c.count > 0;
    return 0;
}

static char *msf_pr_id_str(const json_node_t *v) {
    char buf[64];
    if (v->type == JSON_STRING) return strdup(v->str_val ? v->str_val : "");
    if (v->type == JSON_BOOL) return strdup(v->bool_val ? "True" : "False");
    if (v->type == JSON_NUMBER) {
        long long iv = (long long)v->num_val;
        if ((double)iv == v->num_val) snprintf(buf, sizeof(buf), "%lld", iv);
        else snprintf(buf, sizeof(buf), "%g", v->num_val);
        return strdup(buf);
    }
    return strdup("");
}

char *msf_prune_replaced_custom(const struct json_t *fx) {
    json_node_t *events = json_new_array();
    const char *base_url = msf_pr_fx_str(fx, "base_url");
    const char *provider_name = msf_pr_fx_str(fx, "provider_name");
    const char *prefix = msf_pr_fx_str(fx, "pool_prefix");
    json_node_t *root;
    char *result;
    {
        json_node_t *ev = json_new_array();
        json_array_append(ev, json_new_string("candidates"));
        json_array_append(ev, json_new_string(base_url));
        if (provider_name[0]) json_array_append(ev, json_new_string(provider_name));
        else json_array_append(ev, json_new_null());
        json_array_append(events, ev);
    }
    const json_node_t *cand = fx ? json_obj_get(fx, "candidates") : NULL;
    char **active = NULL;
    long nactive = 0, i;
    if (!cand || cand->type != JSON_ARRAY) goto done;
    if (json_array_count(cand) > 0) {
        active = (char **)calloc(json_array_count(cand), sizeof(char *));
        if (!active) goto done;
    }
    for (i = 0; i < (long)json_array_count(cand); i++) {
        active[nactive] = msf_pr_key_str(json_get(cand, (size_t)i));
        if (active[nactive]) nactive++;
    }
    if (nactive == 0) goto done;
    {
        json_node_t *ev = json_new_array();
        json_array_append(ev, json_new_string("read_pool"));
        json_array_append(events, ev);
    }
    const json_node_t *pools = json_obj_get(fx, "pools");
    if (!pools || pools->type != JSON_OBJECT) goto done;
    for (i = 0; i < (long)pools->c.count; i++) {
        const char *key = pools->c.keys[i];
        const json_node_t *entries = pools->c.items[i];
        json_node_t *retained, *removed, *ev;
        long j, nremoved = 0;
        int in_active = 0;
        if (strncmp(key, prefix, strlen(prefix)) != 0) continue;
        for (long a = 0; a < nactive; a++) if (strcmp(key, active[a]) == 0) { in_active = 1; break; }
        if (in_active) continue;
        if (!entries || entries->type != JSON_ARRAY) continue;
        retained = json_new_array();
        removed = json_new_array();
        for (j = 0; j < (long)json_array_count(entries); j++) {
            const json_node_t *e = json_get(entries, (size_t)j);
            const json_node_t *src = (e && e->type == JSON_OBJECT) ? json_obj_get(e, "source") : NULL;
            int is_mc = src && src->type == JSON_STRING && src->str_val && strcmp(src->str_val, "model_config") == 0;
            if (is_mc) {
                const json_node_t *idn = json_obj_get(e, "id");
                nremoved++;
                if (msf_pr_truthy(idn)) {
                    char *ids = msf_pr_id_str(idn);
                    json_array_append(removed, json_new_string(ids ? ids : ""));
                    free(ids);
                }
            } else {
                json_array_append(retained, json_copy(e));
            }
        }
        if (nremoved > 0) {
            ev = json_new_array();
            json_array_append(ev, json_new_string("write_pool"));
            json_array_append(ev, json_new_string(key));
            json_array_append(ev, retained);
            json_array_append(ev, removed);
            json_array_append(events, ev);
        } else {
            json_free(retained);
            json_free(removed);
        }
    }
done:
    if (active) { for (i = 0; i < nactive; i++) free(active[i]); free(active); }
    root = json_new_object();
    json_object_set(root, "events", events);
    result = json_serialize(root);
    json_free(root);
    return result;
}

/* PoP: msf_existing_api_key_for_model_flow @ hermes_cli/model_setup_flows_common.py:_existing_api_key_for_model_flow
 * One-line delegate in the reference: the resolve call is the seam. fx
 * scripts its answer (secret key/source pair) and the pconfig identity
 * projection recorded with the call. */
char *msf_existing_api_key_for_model_flow(const struct json_t *fx) {
    const char *provider_id = msf_pr_fx_str(fx, "provider_id");
    const json_node_t *pc = fx ? json_obj_get(fx, "pconfig") : NULL;
    const json_node_t *sec = fx ? json_obj_get(fx, "secret") : NULL;
    const json_node_t *pcid = (pc && pc->type == JSON_OBJECT) ? json_obj_get(pc, "id") : NULL;
    json_node_t *events = json_new_array();
    json_node_t *ev = json_new_array();
    json_node_t *res = json_new_array();
    json_node_t *root = json_new_object();
    char *result;
    json_array_append(ev, json_new_string("resolve_secret"));
    json_array_append(ev, json_new_string(provider_id));
    if (pcid && pcid->type == JSON_STRING && pcid->str_val) json_array_append(ev, json_new_string(pcid->str_val));
    else json_array_append(ev, json_new_null());
    json_array_append(events, ev);
    json_array_append(res, json_new_string(msf_pr_fx_str(sec, "key")));
    json_array_append(res, json_new_string(msf_pr_fx_str(sec, "source")));
    json_object_set(root, "events", events);
    json_object_set(root, "result", res);
    result = json_serialize(root);
    json_free(root);
    return result;
}
