/* gate: real__gateway_hosted_rooms_py___event_from_row — _event_from_row against src/gateway/hosted_rooms_gaps3.c
 *
 * The fixture input is one JSON object holding the row's columns (`row`) and the keyword-only
 * `idempotent` flag, because that is the shape both sides need: the C port takes a JSON row, and
 * the twin runtime hands a fixture object to the live function by parameter name.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

extern char *event_from_row(const char *row, int idempotent);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _event_from_row <fixture-json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_event_from_row");

        char *err = NULL;
        json_t *in = json_parse(argv[i], &err);
        const char *res = "";
        char *owned = NULL;

        if (in && in->type == JSON_OBJECT) {
            json_t *row = json_obj_get(in, "row");
            int idem = json_get_bool(in, "idempotent", false);
            /* The DB stores actor_json/payload_json as TEXT. The fixture carries them as real
             * objects -- a window command line cannot pass a nested escaped string without
             * eating the escapes (measured: they arrived unescaped and the port answered
             * "actor": null) -- so the text form is built here, which is what the row holds. */
            json_t *built = json_object();
            const char *text_cols[] = { "actor_json", "payload_json", NULL };
            if (row && row->type == JSON_OBJECT) {
                for (size_t k = 0; k < row->c.count; k++) {
                    const char *key = row->c.keys[k];
                    json_t *val = row->c.items[k];
                    int is_text_col = 0;
                    for (int t = 0; text_cols[t]; t++)
                        if (strcmp(key, text_cols[t]) == 0) is_text_col = 1;
                    if (is_text_col && val) {
                        char *inner = json_dumps_default(val);
                        json_set(built, key, json_string(inner ? inner : "null"));
                        free(inner);
                    } else {
                        /* json_set takes ownership of what it is given and frees the node it
                         * replaces, so a child of `row` cannot be handed over -- copy it. */
                        char *err2 = NULL;
                        char *vtext = json_dumps_default(val);
                        json_t *copy = vtext ? json_parse(vtext, &err2) : NULL;
                        free(err2);
                        free(vtext);
                        if (copy) json_set(built, key, copy);
                    }
                }
            }
            char *row_text = json_dumps_default(built);
            owned = event_from_row(row_text ? row_text : "{}", idem);
            free(row_text);
            json_free(built);
            if (owned) res = owned;
        }

        WCUP_VALSTR(res);
        if (getenv("WC_SHOW")) fprintf(stderr, "VAL %s\n", res);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_event_from_row");

        free(owned);
        if (in) json_free(in);
        free(err);
    }
    return 0;
}
