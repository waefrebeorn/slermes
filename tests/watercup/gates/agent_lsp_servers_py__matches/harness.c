/* gate: agent_lsp_servers_py__matches (wired) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"

extern bool lsp_server_matches(const char *extensions_json, const char *file_path);

static void run_one(const char *arg) {
    WCUP_BEGIN("lsp_server_matches");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    char *ext_json = NULL;
    const json_t *ev = fx ? json_obj_get(fx, "extensions") : NULL;
    if (ev) ext_json = json_dumps_default((json_t *)ev);
    const json_t *pv = fx ? json_obj_get(fx, "path") : NULL;
    const char *path = (pv && pv->type == JSON_STRING) ? pv->str_val : NULL;
    bool r = lsp_server_matches(ext_json, path);
    WCUP_VALSTR(r ? "true" : "false");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("lsp_server_matches");
    free(ext_json);
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
