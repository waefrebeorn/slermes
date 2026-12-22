/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"


extern char *cli_apply_backslash_cont_json(const json_t *fx);
static void run_one(const char *arg) {
    WCUP_BEGIN("cli_apply_backslash_cont_json");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    {
        const json_t *hv = json_obj_get(fx, "text_hex");
        if (hv && hv->type == JSON_STRING && hv->str_val) {
            const char *hx = hv->str_val;
            size_t hl = strlen(hx) / 2;
            char *decoded = malloc(hl + 1);
            for (size_t hi = 0; hi < hl; hi++) {
                char hi_c[3] = {hx[hi*2], hx[hi*2+1], 0};
                long v = strtol(hi_c, NULL, 16);
                decoded[hi] = (char)(v & 0xff);
            }
            decoded[hl] = 0;
            json_object_set(fx, "text", json_string(decoded));
            free(decoded);
        }
    }
    char *r = cli_apply_backslash_cont_json(fx);
    WCUP_VALSTR(r ? r : "null");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cli_apply_backslash_cont_json");
    free(r);
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
