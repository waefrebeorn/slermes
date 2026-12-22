/* gate: real__agent_context_compressor_py__classify_summary_content (wired) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern char *cc_classify_summary_content_p(const json_t *content, int paraphrased);

static void run_one(const char *arg) {
    WCUP_BEGIN("cc_classify_summary_content_p");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *c = fx ? json_obj_get(fx, "content") : NULL;
    const json_t *pv = fx ? json_obj_get(fx, "paraphrased") : NULL;
    int para = (pv && pv->type == JSON_BOOL && pv->bool_val) ? 1 : 0;
    char *r = cc_classify_summary_content_p(c, para);
    WCUP_VALSTR(r ? r : "null");
    free(r);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cc_classify_summary_content_p");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
