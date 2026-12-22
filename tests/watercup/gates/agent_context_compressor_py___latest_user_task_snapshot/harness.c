/* gate: agent_context_compressor_py___latest_user_task_snapshot
 * Wired harness (was a traced copy calling the tab-packed
 * ctxc_u_* fragment). Calls cc_latest_user_task_snapshot on
 * the fixture messages array; renders the snapshot string
 * or "" for Python None. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern char *cc_latest_user_task_snapshot(const json_t *messages);

static void run_one(const char *arg) {
    WCUP_BEGIN("cc_latest_user_task_snapshot");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    /* hex-wrapped fixture (wc_fast argv quoting desyncs on quotes) */
    const json_t *hx = fx ? json_obj_get(fx, "messages_hex") : NULL;
    if (hx && hx->type == JSON_STRING && hx->str_val) {
        const char *h = hx->str_val;
        size_t hl = strlen(h);
        char *bytes = malloc(hl / 2 + 1);
        size_t bi = 0;
        for (size_t i = 0; i + 1 < hl; i += 2) {
            unsigned int v = 0;
            sscanf(h + i, "%2x", &v);
            bytes[bi++] = (char)v;
        }
        bytes[bi] = '\0';
        json_t *inner = json_parse(bytes, &err);
        free(bytes);
        if (fx) json_free(fx);
        fx = inner;
    }
    char *r = cc_latest_user_task_snapshot(fx);
    WCUP_VALSTR(r ? r : "");
    free(r);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cc_latest_user_task_snapshot");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s cc_latest_user_task_snapshot <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
