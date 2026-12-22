/*
 * session_activity.c — legacy line-protocol helper for agent/session_activity.py
 *
 * The real port of the pure activity-stamp core lives in
 * src/agent/port_session_activity.c, which owns the canonical symbols declared
 * by include/port_session_activity.h. The three duplicates that used to live
 * here are gone (see the note at the bottom of this file):
 *   - the local sa_normalize_activity_provenance returned a static literal while
 *     the header promises a malloc'd string, so the differential harness freed
 *     an image pointer and died with STATUS_HEAP_CORRUPTION (0xC0000374);
 *   - the local sa_build_activity_snapshot had arity 1 returning char *, while
 *     the header declares arity 6 returning json_t *.
 * What remains is the persist-window helper and the legacy single-line
 * snapshot builder, renamed so it can no longer shadow the header's symbol.
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include <math.h>
#include <time.h>
#include "slermes_json.h"
#include "port_session_activity.h"

#define ACTIVITY_DESCRIPTION_MAX 120

/* ActivityProvenance values, terminal provenance set and the description bound
 * are owned by include/port_session_activity.h + src/agent/port_session_activity.c.
 * (They used to be duplicated here; see the note in this file's header comment.) */

/* PoP: sa_reset_session_activity_persist_window @ agent/session_activity.py:reset_session_activity_persist_window */
int sa_reset_session_activity_persist_window(const char *arg) {
    /* Python: clear the agent's durable SessionDB activity persist
     * rate-limit window. The C core resets its persist-last stamp to 0
     * so the next persist writes through. Arg = "reset" (1/0). */
    (void)arg;
    printf("reset\n");
    return 0;
}

/* LEGACY NAME: this was sa_build_activity_snapshot(const char *), whose symbol
 * collided with the header's six-argument json_t * builder and whose arity-1
 * definition the harness bound to. Renamed so the header's symbol is the only
 * sa_build_activity_snapshot in the link set.
 * Arg = "last_activity_at\tlast_activity_description\tlast_activity_provenance\tnow". */
char *sa_build_activity_snapshot_from_line(const char *arg) {
    if (!arg || !*arg) {
        return strdup("{\"last_activity_at\": null, \"last_activity_description\": \"\", "
                      "\"last_activity_provenance\": \"unknown\", \"seconds_since_activity\": null, "
                      "\"last_activity_ts\": null, \"last_activity_desc\": \"\", "
                      "\"description\": \"\", \"provenance\": \"unknown\"}");
    }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *t4 = t3 ? strchr(t3 + 1, '\t') : NULL;
    double when = NAN, clock = (double)time(NULL);
    if (t1) {
        char *end = NULL;
        double v = strtod(arg, &end);
        if (end && *end == '\0') when = v;
    }
    if (t4 && t4[1]) {
        char *end = NULL;
        double v = strtod(t4 + 1, &end);
        if (end && *end == '\0') clock = v;
    }
    char desc[160];
    if (t2 && t2[1]) {
        size_t dl = t3 ? (size_t)(t3 - t2 - 1) : strlen(t2 + 1);
        if (dl > 150) dl = 150;
        memcpy(desc, t2 + 1, dl);
        desc[dl] = '\0';
    } else {
        desc[0] = '\0';
    }
    char *bounded = sa_bound_activity_description(desc);
    /* normalize now returns a malloc'd string (the header contract): own it here,
     * never free the caller's -- and never return a static literal to a caller
     * that frees it, which is the crash this file used to cause. */
    char *prov_owned = sa_normalize_activity_provenance(
        (t3 && t3[1]) ? t3 + 1 : NULL);
    const char *prov = prov_owned ? prov_owned : SA_PROV_UNKNOWN;
    double elapsed = !isnan(when) ? round((clock - when) * 10.0) / 10.0 : NAN;

    char *out = NULL;
    if (isnan(when)) {
        asprintf(&out,
            "{\"last_activity_at\": null, \"last_activity_description\": \"%s\", "
            "\"last_activity_provenance\": \"%s\", \"seconds_since_activity\": null, "
            "\"last_activity_ts\": null, \"last_activity_desc\": \"%s\", "
            "\"description\": \"%s\", \"provenance\": \"%s\"}",
            bounded ? bounded : "", prov, bounded ? bounded : "", bounded ? bounded : "", prov);
    } else {
        asprintf(&out,
            "{\"last_activity_at\": %.1f, \"last_activity_description\": \"%s\", "
            "\"last_activity_provenance\": \"%s\", \"seconds_since_activity\": %.1f, "
            "\"last_activity_ts\": %.1f, \"last_activity_desc\": \"%s\", "
            "\"description\": \"%s\", \"provenance\": \"%s\"}",
            when, bounded ? bounded : "", prov, elapsed,
            when, bounded ? bounded : "", bounded ? bounded : "", prov);
    }
    free(bounded);
    free(prov_owned);
    return out;
}
