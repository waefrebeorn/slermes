/* gate: _strip_images_from_content -- wired to the real port in src/agent/context.c.
 * The previous harness called gw_restart_pending_core (an unrelated gateway fn) and never
 * touched the port. Contract: python returns the SAME object when the content carries no
 * image part, else a new content with image parts replaced by a text placeholder. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

extern json_t *json_strip_images_from_content(const json_t *content);

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("strip_images_from_content");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        if (err) free(err);
        const json_t *content = fx ? json_obj_get(fx, "content") : NULL;
        json_t *r = json_strip_images_from_content(content);
        if (r == content) {
            WCUP_VALSTR("same");
        } else {
            char *s = r ? json_serialize(r) : NULL;
            char buf[8192];
            snprintf(buf, sizeof buf, "new|%s", s ? s : "null");
            free(s);
            WCUP_VALSTR(buf);
            if (r) json_free(r);
        }
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("strip_images_from_content");
        if (fx) json_free(fx);
    }
    return 0;
}
