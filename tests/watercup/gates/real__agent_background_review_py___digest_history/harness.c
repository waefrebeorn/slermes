/* gate: _digest_history
 * Wired harness: calls digest_history (background_review.c)
 * with the Python default tail=24, rendering the twin
 * count:<len> projection. The previous harness echoed the
 * fixture expected field. Messages resolution mirrors the
 * twin: absent/empty -> [].
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
extern json_t *digest_history(const json_t *messages_snapshot, int tail);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_digest_history");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *mv = fx ? json_obj_get(fx, "messages") : NULL;
        json_t *owned = NULL;
        const json_t *msgs = mv;
        if (!mv || mv->type != JSON_ARRAY || json_len(mv) == 0) {
            owned = json_array();
            msgs = owned;
        }
        json_t *out = digest_history(msgs, 24);
        char buf[64];
        if (out && out->type == JSON_ARRAY)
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
        WCUP_END("_digest_history");
    }
    return 0;
}
