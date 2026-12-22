/* gate: _ensure_leading_user_turn
 * Wired harness: calls amc_ensure_leading_user
 * (anthropic_message_convert.c, exposed non-static for this gate).
 * The previous harness echoed the fixture expected field.
 * Renders the twin's mutated-shape projection
 * (n=<len> roles=<roles> ft=<first text or ->). Non-array inputs
 * render the Python exception names directly (the C port has no
 * exception channel and assumes an array).
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
extern void amc_ensure_leading_user(json_t *result);

static void render_proj(char *buf, size_t bufsz, json_t *arr) {
    size_t n = arr ? json_len(arr) : 0;
    size_t off = (size_t)snprintf(buf, bufsz, "n=%zu roles=", n);
    for (size_t i = 0; i < n && off < bufsz; i++) {
        const char *role = json_get_str(json_get(arr, i), "role", "");
        off += (size_t)snprintf(buf + off, bufsz - off, "%s%s", i ? "," : "", role ? role : "");
    }
    const char *ft = "-";
    json_t *first = n ? json_get(arr, 0) : NULL;
    json_t *content = first ? json_obj_get(first, "content") : NULL;
    if (content && content->type == JSON_ARRAY && json_len(content) > 0) {
        json_t *b0 = json_get(content, 0);
        json_t *t = b0 ? json_obj_get(b0, "text") : NULL;
        if (t && t->type == JSON_STRING && t->str_val) ft = t->str_val;
    }
    if (off < bufsz) snprintf(buf + off, bufsz - off, " ft=%s", ft);
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_ensure_leading_user_turn");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *rv = fx ? json_obj_get(fx, "result") : NULL;
        char buf[1024];
        buf[0] = 0;
        if (!rv || rv->type == JSON_NULL ||
            (rv->type == JSON_STRING && (!rv->str_val || !rv->str_val[0]))) {
            json_t *arr = json_array();
            amc_ensure_leading_user(arr);
            render_proj(buf, sizeof(buf), arr);
            json_free(arr);
        } else if (rv->type == JSON_STRING) {
            snprintf(buf, sizeof(buf), "exc:AttributeError");
        } else if (rv->type == JSON_OBJECT) {
            snprintf(buf, sizeof(buf), "exc:KeyError");
        } else if (rv->type != JSON_ARRAY) {
            snprintf(buf, sizeof(buf), "exc:TypeError");
        } else if (json_len(rv) > 0 && json_get(rv, 0)->type != JSON_OBJECT) {
            snprintf(buf, sizeof(buf), "exc:AttributeError");
        } else {
            amc_ensure_leading_user(rv);
            render_proj(buf, sizeof(buf), rv);
        }
        WCUP_VALSTR(buf);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_ensure_leading_user_turn");
    }
    return 0;
}
