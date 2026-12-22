/* gate: _snapshot_review_usage
 * Wired harness: calls snapshot_review_usage
 * (background_review_ports.c) with the fixture agent object,
 * rendering the strengthened twin's value projection. The
 * previous harness echoed the fixture expected field. A NULL
 * port result (unparseable counter string) renders
 * exc:ValueError, mirroring the Python int() failure.
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
extern json_t *snapshot_review_usage(const json_t *review_agent);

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

static void render_field(char *buf, size_t bufsz, const json_t *obj, const char *key) {
    render_val(buf, bufsz, obj ? json_obj_get(obj, key) : NULL);
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_snapshot_review_usage");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *av = fx ? json_obj_get(fx, "agent") : NULL;
        json_t *owned = NULL;
        const json_t *agent = av;
        if (!av || av->type != JSON_OBJECT) {
            owned = json_object();
            agent = owned;
        }
        json_t *out = snapshot_review_usage(agent);
        char buf[1024];
        if (!out) {
            snprintf(buf, sizeof(buf), "exc:ValueError");
        } else {
            char f[128];
            char parts[10][128];
            const char *keys[10] = {"model", "provider", "base_url", "input_tokens",
                                    "output_tokens", "cache_read_tokens", "cache_write_tokens",
                                    "reasoning_tokens", "api_calls", "estimated_cost_usd"};
            for (int k = 0; k < 10; k++) {
                render_field(f, sizeof(f), out, keys[k]);
                snprintf(parts[k], sizeof(parts[k]), "%s", f);
            }
            snprintf(buf, sizeof(buf), "model=%s|provider=%s|base_url=%s|in=%s|out=%s|cr=%s|cw=%s|rt=%s|api=%s|est=%s",
                     parts[0], parts[1], parts[2], parts[3], parts[4], parts[5], parts[6], parts[7], parts[8], parts[9]);
        }
        WCUP_VALSTR(buf);
        if (out) json_free(out);
        if (owned) json_free(owned);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_snapshot_review_usage");
    }
    return 0;
}
