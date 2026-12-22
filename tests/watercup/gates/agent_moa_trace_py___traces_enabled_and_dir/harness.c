/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"


#include <windows.h>
extern char *mt_traces_dir_json(const json_t *fx);
static void run_one(const char *arg) {
    WCUP_BEGIN("mt_traces_dir_json");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *hv = fx ? json_obj_get(fx, "home") : NULL;
    if (hv && hv->type == JSON_STRING && hv->str_val)
        setenv("USERPROFILE", hv->str_val, 1);
    const json_t *ev = fx ? json_obj_get(fx, "env") : NULL;
    if (ev && ev->type == JSON_OBJECT) {
        for (size_t i = 0; i < ev->c.count; i++) {
            json_t *v = ev->c.items[i];
            const char *k = ev->c.keys ? ev->c.keys[i] : NULL;
            if (k && v && v->type == JSON_STRING)
                setenv(k, v->str_val ? v->str_val : "", 1);
        }
    }
    char *r = mt_traces_dir_json(fx);
    WCUP_VALSTR(r ? r : "null");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("mt_traces_dir_json");
    free(r);
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
