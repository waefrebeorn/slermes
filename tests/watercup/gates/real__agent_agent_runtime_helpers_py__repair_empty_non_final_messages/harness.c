/* gate: repair_empty_non_final_messages (keeper)
 * Wired harness: calls repair_empty_non_final_messages
 * (agent_message_payload.c) rendering the twin projection
 * n=<len>|h=<healed>|role:wh,... (wh = content is the live
 * interrupted placeholder). This directory is the keeper the
 * superseded duplicate gate points at; it did not exist.
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "slermes_json.h"
extern json_t *repair_empty_non_final_messages(const json_t *messages);

static const char *const PLACEHOLDER = "[interrupt: no assistant output for this turn]";

static void render_proj(char *buf, size_t bufsz, json_t *arr) {
    size_t n = (arr && arr->type == JSON_ARRAY) ? arr->c.count : 0;
    int healed = 0;
    for (size_t i = 0; i < n; i++) {
        json_t *m = arr->c.items[i];
        json_t *ct = (m && m->type == JSON_OBJECT) ? json_obj_get(m, "content") : NULL;
        if (ct && ct->type == JSON_STRING && ct->str_val &&
            strcmp(ct->str_val, PLACEHOLDER) == 0) healed++;
    }
    size_t off = (size_t)snprintf(buf, bufsz, "n=%zu|h=%d|", n, healed);
    for (size_t i = 0; i < n && off < bufsz; i++) {
        json_t *m = arr->c.items[i];
        const char *role = "-";
        int wh = 0;
        if (m && m->type == JSON_OBJECT) {
            json_t *r = json_obj_get(m, "role");
            if (r && r->type == JSON_STRING && r->str_val) role = r->str_val;
            json_t *ct = json_obj_get(m, "content");
            if (ct && ct->type == JSON_STRING && ct->str_val &&
                strcmp(ct->str_val, PLACEHOLDER) == 0) wh = 1;
        }
        off += (size_t)snprintf(buf + off, bufsz - off, "%s%s:%d", i ? "," : "", role, wh);
    }
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("repair_empty_non_final_messages");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *mv = fx ? json_obj_get(fx, "messages") : NULL;
        json_t *owned = NULL;
        const json_t *msgs = mv;
        if (!mv || mv->type != JSON_ARRAY || mv->c.count == 0) {
            owned = json_array();
            msgs = owned;
        }
        json_t *out = repair_empty_non_final_messages(msgs);
        char buf[4096];
        if (out && out->type == JSON_ARRAY) render_proj(buf, sizeof(buf), out);
        else snprintf(buf, sizeof(buf), "none");
        WCUP_VALSTR(buf);
        if (out) json_free(out);
        if (owned) json_free(owned);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("repair_empty_non_final_messages");
    }
    return 0;
}
