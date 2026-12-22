/* gate: cron_scheduler_py___target_mirror_eligible
 * Wired harness (was a GAP sentinel; port target_mirror_eligible in
 * src/cron/scheduler_gaps.c exists). Input is a JSON object
 * {job,target,global_mirror,origin_match} per the twin walker's
 * JSON-object convention. Every fixture carries origin_match
 * (bool), so the port never reaches its al_call seams
 * (_resolve_origin/_target_matches_origin) and io may be NULL.
 * Seam typedefs below are copied verbatim from scheduler_gaps.c
 * (identical layout by construction; no header declares them).
 * Twin norm renders bool as 1/0; harness emits the same token.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "slermes_json.h"
#include "watercup.h"

typedef struct al_exc { char *kind; char *msg; } al_exc;
typedef json_t *(*al_io_fn)(void *ctx, const char *name, const json_t *args);
typedef struct al_io { al_io_fn call; void *ctx; } al_io;

extern json_t *target_mirror_eligible(const json_t *in, const al_io *io, json_t *state, al_exc *e);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _target_mirror_eligible <json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_target_mirror_eligible");
        char *err = NULL;
        json_t *in = json_parse(argv[i], &err);
        al_exc exc;
        exc.kind = NULL; exc.msg = NULL;
        json_t *result = in ? target_mirror_eligible(in, NULL, NULL, &exc) : NULL;
        const char *tok = "ERR";
        if (result && result->type == JSON_BOOL) tok = result->bool_val ? "1" : "0";
        WCUP_VALSTR(tok);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        puts(cup);
        WCUP_END("_target_mirror_eligible");
        if (result) json_free(result);
        if (in) json_free(in);
        free(exc.kind); free(exc.msg);
        if (err) free(err);
    }
    return 0;
}
