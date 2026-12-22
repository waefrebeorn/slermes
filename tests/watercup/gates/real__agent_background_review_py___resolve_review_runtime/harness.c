/* gate: _resolve_review_runtime
 * Wired harness: calls background_resolve_review_runtime
 * (background_review_ports.c, parent arm) with an agent node
 * materialized from the fixture like the strengthened twin
 * (provider/model defaults "p"/"m", pool marker, runtime and
 * overrides passthrough). The previous harness echoed the
 * fixture expected field. Renders the twin field projection.
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"
extern json_t *background_resolve_review_runtime(const json_t *agent);

static void render_scalar(char *buf, size_t bufsz, const json_t *v) {
    if (!v || v->type == JSON_NULL) { snprintf(buf, bufsz, "None"); return; }
    if (v->type == JSON_STRING) { snprintf(buf, bufsz, "%s", v->str_val ? v->str_val : ""); return; }
    if (v->type == JSON_BOOL) { snprintf(buf, bufsz, "%s", v->bool_val ? "True" : "False"); return; }
    if (v->type == JSON_NUMBER) {
        if (v->num_val == (double)(long long)v->num_val)
            snprintf(buf, bufsz, "%lld", (long long)v->num_val);
        else
            snprintf(buf, bufsz, "%.17g", v->num_val);
        return;
    }
    snprintf(buf, bufsz, "?");
}

static int cmp_str(const void *a, const void *b) {
    return strcmp(*(char *const *)a, *(char *const *)b);
}

static json_t *build_agent(const json_t *fx) {
    const json_t *ad = fx ? json_obj_get(fx, "agent") : NULL;
    if (!ad || ad->type != JSON_OBJECT) ad = NULL;
    json_t *agent = json_object();
    const json_t *v;
    v = ad ? json_obj_get(ad, "provider") : NULL;
    json_set(agent, "provider", v ? json_copy(v) : json_string("p"));
    v = ad ? json_obj_get(ad, "model") : NULL;
    json_set(agent, "model", v ? json_copy(v) : json_string("m"));
    v = ad ? json_obj_get(ad, "runtime") : NULL;
    json_set(agent, "runtime", (v && v->type == JSON_OBJECT) ? json_copy(v) : json_object());
    v = ad ? json_obj_get(ad, "pool") : NULL;
    if (v && v->type == JSON_BOOL && v->bool_val)
        json_set(agent, "credential_pool", json_bool(true));
    v = ad ? json_obj_get(ad, "request_overrides") : NULL;
    json_set(agent, "request_overrides",
             (v && v->type == JSON_OBJECT) ? json_copy(v) : json_object());
    v = ad ? json_obj_get(ad, "max_tokens") : NULL;
    if (v) json_set(agent, "max_tokens", json_copy(v));
    v = ad ? json_obj_get(ad, "acp_command") : NULL;
    if (v) json_set(agent, "acp_command", json_copy(v));
    v = ad ? json_obj_get(ad, "acp_args") : NULL;
    if (v) json_set(agent, "acp_args", json_copy(v));
    return agent;
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_resolve_review_runtime");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *agent = build_agent(fx);
        json_t *out = background_resolve_review_runtime(agent);
        char buf[2048];
        if (!out) {
            snprintf(buf, sizeof(buf), "exc:TypeError");
        } else {
            char f_prov[128], f_model[128], f_key[256], f_base[512], f_mode[128];
            char f_mt[64], f_cmd[256], f_routed[16];
            render_scalar(f_prov, sizeof(f_prov), json_obj_get(out, "provider"));
            render_scalar(f_model, sizeof(f_model), json_obj_get(out, "model"));
            render_scalar(f_key, sizeof(f_key), json_obj_get(out, "api_key"));
            render_scalar(f_base, sizeof(f_base), json_obj_get(out, "base_url"));
            render_scalar(f_mode, sizeof(f_mode), json_obj_get(out, "api_mode"));
            const json_t *pool = json_obj_get(out, "credential_pool");
            const char *pool_s = (pool && pool->type != JSON_NULL) ? "obj" : "None";
            char ov[1024];
            ov[0] = 0;
            const json_t *ovn = json_obj_get(out, "request_overrides");
            if (ovn && ovn->type == JSON_OBJECT && ovn->c.count > 0) {
                char **keys = malloc(ovn->c.count * sizeof(char *));
                if (keys) {
                    for (size_t k = 0; k < ovn->c.count; k++) keys[k] = ovn->c.keys[k];
                    qsort(keys, ovn->c.count, sizeof(char *), cmp_str);
                    size_t off = 0;
                    for (size_t k = 0; k < ovn->c.count && off < sizeof(ov) - 1; k++) {
                        int w = snprintf(ov + off, sizeof(ov) - off, "%s%s", k ? "," : "", keys[k]);
                        if (w > 0) off += (size_t)w;
                    }
                    free(keys);
                }
            }
            render_scalar(f_mt, sizeof(f_mt), json_obj_get(out, "max_tokens"));
            render_scalar(f_cmd, sizeof(f_cmd), json_obj_get(out, "command"));
            char args_s[1024];
            args_s[0] = 0;
            const json_t *args = json_obj_get(out, "args");
            if (args && args->type == JSON_ARRAY) {
                size_t off = 0;
                for (size_t k = 0; k < json_len(args) && off < sizeof(args_s) - 1; k++) {
                    char one[128];
                    render_scalar(one, sizeof(one), json_get(args, k));
                    int w = snprintf(args_s + off, sizeof(args_s) - off, "%s%s", k ? "," : "", one);
                    if (w > 0) off += (size_t)w;
                }
            }
            render_scalar(f_routed, sizeof(f_routed), json_obj_get(out, "routed"));
            snprintf(buf, sizeof(buf),
                     "provider=%s|model=%s|api_key=%s|base_url=%s|api_mode=%s|pool=%s|ov=%s|max_tokens=%s|command=%s|args=%s|routed=%s",
                     f_prov, f_model, f_key, f_base, f_mode, pool_s, ov, f_mt, f_cmd, args_s, f_routed);
        }
        WCUP_VALSTR(buf);
        if (out) json_free(out);
        if (agent) json_free(agent);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_resolve_review_runtime");
    }
    return 0;
}
