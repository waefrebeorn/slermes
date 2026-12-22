/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"


extern char *bcd_chrome_debug_data_dir(void);
static void run_one(const char *arg) {
    WCUP_BEGIN("bcd_chrome_debug_data_dir");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *hv = fx ? json_obj_get(fx, "home") : NULL;
    if (hv && hv->type == JSON_STRING && hv->str_val) {
        setenv("SLERMES_HOME", hv->str_val, 1);
        setenv("USERPROFILE", hv->str_val, 1);
    }
    char *r = bcd_chrome_debug_data_dir();
    char out[1200];
    out[0] = '\0';
    if (r) {
        size_t pos = 0;
        for (const char *q = r; *q && pos + 1 < sizeof(out); q++)
            out[pos++] = (*q == 92) ? '/' : *q;
        out[pos] = '\0';
    }
    WCUP_VALSTR(out);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("bcd_chrome_debug_data_dir");
    free(r);
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
