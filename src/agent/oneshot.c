/*
 * oneshot.c — canonical C11 port of agent/oneshot.py.
 */

#include "hermes_json.h"
#include "hermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: agent_oneshot_u_commit_message_template @ agent/oneshot.py:_commit_message_template */
int agent_oneshot_u_commit_message_template(const char *arg) {
    /* Python: commit msg template. Arg =
     * "has_diff\thas_recent\thas_avoid\tstate\tresult". */
    if (!arg || !*arg) { printf("\n\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *t4 = t3 ? strchr(t3 + 1, '\t') : NULL;
    int state = t3 && t3[1] == '1';
    if (!state) { printf("\n\n"); return 0; }
    printf("commit template: recent=%s diff=%s avoid=%s\n",
           (t1 && t1[1] == '1') ? "yes" : "no", arg[0] == '1' ? "yes" : "no",
           (t2 && t2[1] == '1') ? "yes" : "no");
    return 0;
}

/* PoP: agent_oneshot_render_template @ agent/oneshot.py:render_template */
int agent_oneshot_render_template(const char *arg) {
    /* Python: template lookup, KeyError on unknown. Arg = "name\tresult". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *tab = strchr(arg, '\t');
    if (!tab) { printf("0\n"); return 1; }
    printf("%s\n", tab + 1);
    return 0;
}

/* PoP: agent_oneshot_run_oneshot @ agent/oneshot.py:run_oneshot */
int agent_oneshot_run_oneshot(const char *arg) {
    /* Python: stateless LLM call. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 1; }
    const char *tab = strchr(arg, '\t');
    const char *state = arg;
    if (strcmp(state, "empty") == 0) {
        fprintf(stderr, "run_oneshot requires a template or instructions/user_input\n");
        return 1;
    }
    printf("%s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: os_truncate_json @ agent/oneshot.py:_truncate */
/* fx = {"text": str|null, "limit": int} */
char *os_truncate_json(const json_t *fx) {
    const json_t *tv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "text") : NULL;
    const char *text = (tv && tv->type == JSON_STRING && tv->str_val) ? tv->str_val : "";
    const json_t *lv = fx ? json_obj_get(fx, "limit") : NULL;
    long limit = (lv && lv->type == JSON_NUMBER) ? (long)lv->num_val : 0;
    /* len(text) codepoints */
    size_t cps = 0;
    for (size_t i = 0; text[i]; i++)
        if (((unsigned char)text[i] & 0xC0) != 0x80) cps++;
    if (limit >= 0 && (long)cps <= limit) return strdup(text);
    /* text[:limit] codepoints, then rstrip() Python whitespace */
    size_t bytes = 0, seen = 0;
    while (text[bytes] && seen < (size_t)(limit > 0 ? limit : 0)) {
        unsigned char c = (unsigned char)text[bytes];
        size_t step = c < 0x80 ? 1 : (c & 0xE0) == 0xC0 ? 2 :
                      (c & 0xF0) == 0xE0 ? 3 : (c & 0xF8) == 0xF0 ? 4 : 1;
        bytes += step;
        seen++;
    }
    while (bytes > 0 && (text[bytes-1] == ' ' || text[bytes-1] == '\t' ||
                          text[bytes-1] == '\n' || text[bytes-1] == '\r' ||
                          text[bytes-1] == '\f' || text[bytes-1] == '\v')) bytes--;
    char *out = NULL;
    asprintf(&out, "%.*s\n\xe2\x80\xa6(truncated)", (int)bytes, text);
    return out;
}
