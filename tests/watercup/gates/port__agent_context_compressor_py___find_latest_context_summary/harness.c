/* gate: find-context-summaries family (KIND baked per gate) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern int cc_find_context_summaries(const json_t *messages, int start, int end,
                                     int *out_idx, char **out_bodies, int limit);

#ifndef FIND_KIND
#define FIND_KIND 1
#endif

static void run_one(const char *arg) {
    WCUP_BEGIN("cc_find_context_summaries");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *hx = fx ? json_obj_get(fx, "messages_hex") : NULL;
    if (hx && hx->type == JSON_STRING && hx->str_val) {
        const char *hh = hx->str_val;
        size_t hl = strlen(hh);
        char *bytes = malloc(hl / 2 + 1);
        size_t bi = 0;
        for (size_t i = 0; i + 1 < hl; i += 2) {
            unsigned int v = 0;
            sscanf(hh + i, "%2x", &v);
            bytes[bi++] = (char)v;
        }
        bytes[bi] = '\0';
        json_t *inner = json_parse(bytes, &err);
        free(bytes);
        if (fx) json_free(fx);
        fx = inner;
    }
    json_t *msgs = fx ? json_obj_get(fx, "messages") : NULL;
    const json_t *sv = fx ? json_obj_get(fx, "start") : NULL;
    const json_t *ev = fx ? json_obj_get(fx, "end") : NULL;
    int start = (sv && sv->type == JSON_NUMBER) ? (int)sv->num_val : 0;
    int end = (ev && ev->type == JSON_NUMBER) ? (int)ev->num_val : 0;
    int idxs[64];
    char *bodies[64];
    memset(bodies, 0, sizeof(bodies));
    int count = cc_find_context_summaries(msgs, start, end, idxs, bodies, 64);
    static char pack[16384];
    pack[0] = '\0';
    if (FIND_KIND == 1) {
        if (count > 0)
            snprintf(pack, sizeof(pack), "%d|%s", idxs[count - 1], bodies[count - 1]);
        else
            snprintf(pack, sizeof(pack), "null|");
    } else {
        for (int i = 0; i < count; i++) {
            char line[4096];
            snprintf(line, sizeof(line), "%s%d:%s", i ? ";" : "", idxs[i],
                     bodies[i] ? bodies[i] : "");
            strncat(pack, line, sizeof(pack) - strlen(pack) - 1);
        }
    }
    WCUP_VALSTR(pack);
    for (int i = 0; i < count; i++) free(bodies[i]);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cc_find_context_summaries");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
