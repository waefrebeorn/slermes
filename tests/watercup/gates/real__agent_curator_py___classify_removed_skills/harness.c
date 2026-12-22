/* gate: _classify_removed_skills
 * Wired harness: calls curator_classify_removed_skills_json
 * (curator_ports.c) with fixture arrays passed through (absent
 * -> NULL, which the port reads as empty like the twin's `or []`).
 * The previous harness echoed the fixture expected field.
 * Renders cons:name>into@evidence;...|pruned:name,...
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
extern json_t *curator_classify_removed_skills_json(const json_t *removed, const json_t *added,
                                                    const json_t *after_names, const json_t *tool_calls);

static const char *s_or_empty(const json_t *v) {
    return (v && v->type == JSON_STRING && v->str_val) ? v->str_val : "";
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_classify_removed_skills");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *out = curator_classify_removed_skills_json(
            fx ? json_obj_get(fx, "removed") : NULL,
            fx ? json_obj_get(fx, "added") : NULL,
            fx ? json_obj_get(fx, "after_names") : NULL,
            fx ? json_obj_get(fx, "tool_calls") : NULL);
        char buf[8192];
        buf[0] = 0;
        if (out) {
            size_t off = 0;
            int w = snprintf(buf, sizeof(buf), "cons:");
            if (w > 0) off = (size_t)w;
            const json_t *cons = json_obj_get(out, "consolidated");
            if (cons && cons->type == JSON_ARRAY) {
                for (size_t k = 0; k < json_len(cons) && off < sizeof(buf) - 1; k++) {
                    const json_t *e = json_get(cons, k);
                    w = snprintf(buf + off, sizeof(buf) - off, "%s%s>%s@%s", k ? ";" : "",
                                 s_or_empty(e ? json_obj_get(e, "name") : NULL),
                                 s_or_empty(e ? json_obj_get(e, "into") : NULL),
                                 s_or_empty(e ? json_obj_get(e, "evidence") : NULL));
                    if (w > 0) off += (size_t)w;
                }
            }
            w = snprintf(buf + off, sizeof(buf) - off, "|pruned:");
            if (w > 0) off += (size_t)w;
            const json_t *pr = json_obj_get(out, "pruned");
            if (pr && pr->type == JSON_ARRAY) {
                for (size_t k = 0; k < json_len(pr) && off < sizeof(buf) - 1; k++) {
                    const json_t *e = json_get(pr, k);
                    w = snprintf(buf + off, sizeof(buf) - off, "%s%s", k ? "," : "",
                                 s_or_empty(e ? json_obj_get(e, "name") : NULL));
                    if (w > 0) off += (size_t)w;
                }
            }
        }
        WCUP_VALSTR(buf);
        if (out) json_free(out);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_classify_removed_skills");
    }
    return 0;
}
