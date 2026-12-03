/* gate: real__gateway_hosted_rooms_py___room_from_row — _room_from_row against hosted_rooms_rows.c
 *
 * The fixture input is one JSON object: `row` holds the columns and `idempotent` the keyword-only
 * flag. members_json is carried as a real list and turned into the TEXT column here, because a
 * Windows command line cannot hand a harness a nested escaped string without eating the escapes.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

extern char *room_from_row(const char *row, int idempotent);

static json_t *copy_of(json_t *v) {
    if (!v) return NULL;
    char *err = NULL;
    char *text = json_dumps_default(v);
    json_t *copy = text ? json_parse(text, &err) : NULL;
    free(err);
    free(text);
    return copy;
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _room_from_row <fixture-json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_room_from_row");

        char *err = NULL;
        json_t *in = json_parse(argv[i], &err);
        const char *res = "";
        char *owned = NULL;

        if (in && in->type == JSON_OBJECT) {
            json_t *row = json_obj_get(in, "row");
            int idem = json_get_bool(in, "idempotent", false);
            json_t *built = json_object();
            const char *text_cols[] = { "members_json", NULL };
            if (row && row->type == JSON_OBJECT) {
                for (size_t k = 0; k < row->c.count; k++) {
                    const char *key = row->c.keys[k];
                    json_t *val = row->c.items[k];
                    int is_text_col = 0;
                    for (int t = 0; text_cols[t]; t++)
                        if (strcmp(key, text_cols[t]) == 0) is_text_col = 1;
                    json_t *copy = copy_of(val);
                    if (!copy) continue;
                    if (is_text_col) {
                        char *inner = json_dumps_default(copy);
                        json_free(copy);
                        copy = json_string(inner ? inner : "null");
                        free(inner);
                    }
                    json_set(built, key, copy);
                }
            }
            char *row_text = json_dumps_default(built);
            owned = room_from_row(row_text ? row_text : "{}", idem);
            free(row_text);
            json_free(built);
            if (owned) res = owned;
        }

        WCUP_VALSTR(res);
        if (getenv("WC_SHOW")) fprintf(stderr, "VAL %s\n", res);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_room_from_row");

        free(owned);
        if (in) json_free(in);
        free(err);
    }
    return 0;
}
