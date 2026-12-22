/* gate: real__agent_model_metadata_py___extract_first_int
 *
 * WIRED TO THE PORT (was a gap sentinel returning the function's name).
 * Port: src/agent/provider_metadata.c::extract_first_int.
 *
 * Python walks _iter_nested_dicts(payload) (DFS; the dict, then its values in
 * insertion order, arrays per item) and returns the first value whose KEY is in
 * {k.lower() for k in keys} AND survives _coerce_reasonable_int. Item order decides
 * the answer when two candidate keys sit side by side, and a bool is not an int.
 *
 * Fixture: {"payload": {...}, "keys": ["Context_Length", ...]} -- keys are lowercased
 * exactly as Python builds its keyset.
 */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"
#include "slermes_json.h"

extern int extract_first_int(const json_t *payload, const char **keys);

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness _extract_first_int <case-json>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_extract_first_int");
        json_t *c = json_parse(argv[i], NULL);
        char txt[32] = "null";
        if (c && c->type == JSON_OBJECT) {
            json_t *payload = json_obj_get(c, "payload");
            json_t *keys = json_obj_get(c, "keys");
            const char **ks = NULL;
            size_t kn = 0;
            if (keys && keys->type == JSON_ARRAY) {
                kn = json_len(keys);
                ks = (const char **)calloc(kn + 1, sizeof(*ks));
                for (size_t k = 0; k < kn; k++) {
                    json_t *e = json_get(keys, k);
                    const char *v = (e && e->type == JSON_STRING) ? e->str_val : "";
                    char *l = strdup(v);
                    for (char *q = l; *q; q++) *q = (char)tolower((unsigned char)*q);
                    ks[k] = l;
                }
            }
            int r = extract_first_int(payload, ks);
            for (size_t k = 0; k < kn; k++) free((void *)ks[k]);
            free((void *)ks);
            if (r >= 0) snprintf(txt, sizeof txt, "%d", r);
        }
        WCUP_VALSTR(txt);
        if (c) json_free(c);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        WCUP_END("_extract_first_int");
    }
    return 0;
}
