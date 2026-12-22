/* gate: _background_review_task_config
 * Wired harness: calls background_review_task_config
 * (background_review_ports.c), rendering the twin
 * count:<members> projection. The previous harness echoed
 * the fixture expected field. task_cfg resolution mirrors
 * the twin: falsy -> {} (empty object), else the node as-is
 * (the port maps non-objects to {} like Python).
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
extern json_t *background_review_task_config(const json_t *task_cfg);

static int py_falsy(json_t *v) {
    if (!v) return 1;
    switch (v->type) {
        case JSON_NULL: return 1;
        case JSON_BOOL: return v->bool_val ? 0 : 1;
        case JSON_NUMBER: return v->num_val == 0;
        case JSON_STRING: return (!v->str_val || !v->str_val[0]);
        default: return v->c.count == 0;
    }
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_background_review_task_config");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *tv = fx ? json_obj_get(fx, "task_cfg") : NULL;
        json_t *owned = NULL;
        const json_t *task_cfg = tv;
        if (py_falsy(tv)) {
            owned = json_object();
            task_cfg = owned;
        }
        json_t *out = background_review_task_config(task_cfg);
        char buf[64];
        if (out && out->type == JSON_OBJECT)
            snprintf(buf, sizeof(buf), "count:%zu", (size_t)out->c.count);
        else
            snprintf(buf, sizeof(buf), "none");
        WCUP_VALSTR(buf);
        if (out) json_free(out);
        if (owned) json_free(owned);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_background_review_task_config");
    }
    return 0;
}
