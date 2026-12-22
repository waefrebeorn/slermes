/* gate: real__agent_image_routing_py___should_probe_ollama_vision
 * Wired harness (was a GAP sentinel returning a constant; the port
 * should_probe_ollama_vision in src/agent/image_routing.c exists).
 * Input is a JSON object {"provider":..,"base_url":..,"api_key":..}
 * matching the twin walker's JSON-object convention. The C port takes
 * (provider, base_url); api_key is parsed by the twin only.
 * Fixtures stay on the early branches (provider match / empty
 * base_url) so neither side touches the network: the detect-probe
 * branch is unmeasured here (see gate.json note).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "slermes_json.h"
#include "watercup.h"

extern bool should_probe_ollama_vision(const char *provider, const char *base_url);

static const char *field_str(json_t *doc, const char *name) {
    json_t *v = json_obj_get(doc, name);
    if (v && v->type == JSON_STRING && v->str_val) return v->str_val;
    return "";
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _should_probe_ollama_vision <json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_should_probe_ollama_vision");
        char *err = NULL;
        json_t *doc = json_parse(argv[i], &err);
        const char *provider = doc ? field_str(doc, "provider") : "";
        const char *base_url = doc ? field_str(doc, "base_url") : "";
        bool result = should_probe_ollama_vision(provider, base_url);
        WCUP_VALSTR(result ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        puts(cup);
        WCUP_END("_should_probe_ollama_vision");
        if (doc) json_free(doc);
        if (err) free(err);
    }
    return 0;
}
