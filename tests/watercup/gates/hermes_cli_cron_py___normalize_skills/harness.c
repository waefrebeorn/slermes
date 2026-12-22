/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"


extern struct json_t *w12_clicronli_42411f_normalize_skills(const struct json_t *values);
static void run_one(const char *arg) {
    WCUP_BEGIN("w12_normalize_skills");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *skills = fx ? json_obj_get(fx, "skills") : NULL;
    const json_t *single = fx ? json_obj_get(fx, "single") : NULL;
    char out[2048];
    if (!skills && !single) {
        snprintf(out, sizeof(out), "null");
    } else {
        json_t *arr = json_array();
        if (skills && skills->type == JSON_ARRAY) {
            for (size_t i = 0; i < skills->c.count; i++)
                json_append(arr, json_copy((json_t *)skills->c.items[i]));
        } else {
            json_append(arr, single ? json_copy((json_t *)single) : json_null());
        }
        json_t *r = w12_clicronli_42411f_normalize_skills(arr);
        json_free(arr);
        out[0] = '\0';
        if (r && r->type == JSON_ARRAY) {
            size_t pos = 0;
            for (size_t i = 0; i < r->c.count; i++) {
                const json_t *v = r->c.items[i];
                const char *s = (v && v->type == JSON_STRING && v->str_val) ? v->str_val : "";
                pos += snprintf(out + pos, sizeof(out) - pos, "%s%s", i ? "," : "", s);
            }
        }
        json_free(r);
    }
    WCUP_VALSTR(out);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("w12_normalize_skills");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
