/* gate: build_memory_write_metadata
 * Wired harness: calls background_memory_write_metadata
 * (background_review_ports.c) with agent/kw nodes materialized
 * from the fixture like the strengthened twin (session/parent/
 * platform defaults "s"/"p"/"cli" only when the key is absent).
 * The previous harness echoed the fixture expected field.
 * Renders k=v pairs in insertion order.
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
extern json_t *background_memory_write_metadata(const json_t *agent, const json_t *kw);

static void render_val(char *buf, size_t bufsz, const json_t *v) {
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

static void set_default(json_t *obj, const json_t *src, const char *key, const char *deflt) {
    const json_t *v = src ? json_obj_get(src, key) : NULL;
    json_set(obj, key, v ? json_copy(v) : json_string(deflt));
}

static void set_if_present(json_t *obj, const json_t *src, const char *key) {
    const json_t *v = src ? json_obj_get(src, key) : NULL;
    if (v) json_set(obj, key, json_copy(v));
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("build_memory_write_metadata");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        const json_t *ad = fx ? json_obj_get(fx, "agent") : NULL;
        if (!ad || ad->type != JSON_OBJECT) ad = NULL;
        json_t *agent = json_object();
        set_default(agent, ad, "session_id", "s");
        set_default(agent, ad, "_parent_session_id", "p");
        set_default(agent, ad, "platform", "cli");
        set_if_present(agent, ad, "_memory_write_origin");
        set_if_present(agent, ad, "_memory_write_context");
        json_t *kw = json_object();
        set_if_present(kw, fx, "write_origin");
        set_if_present(kw, fx, "execution_context");
        set_if_present(kw, fx, "task_id");
        set_if_present(kw, fx, "tool_call_id");
        json_t *out = background_memory_write_metadata(agent, kw);
        char buf[2048];
        buf[0] = 0;
        if (out && out->type == JSON_OBJECT) {
            size_t off = 0;
            for (size_t k = 0; k < out->c.count && off < sizeof(buf) - 1; k++) {
                char one[256];
                render_val(one, sizeof(one), out->c.items[k]);
                int w = snprintf(buf + off, sizeof(buf) - off, "%s%s=%s",
                                 k ? "|" : "", out->c.keys[k], one);
                if (w > 0) off += (size_t)w;
            }
        } else {
            snprintf(buf, sizeof(buf), "none");
        }
        WCUP_VALSTR(buf);
        if (out) json_free(out);
        json_free(agent);
        json_free(kw);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("build_memory_write_metadata");
    }
    return 0;
}
