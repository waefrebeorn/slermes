/* scheduler_turn_verdict.h — turn-level failure evidence shared by cron execution and receipt recovery.
 *
 * PoP: scheduler_turn_verdict @ cron/scheduler_turn_verdict.py
 *
 * Two pure predicates decide whether a finished turn is a FAILED turn:
 *   _cron_failure_marker_error(text)  -- the exact "[CRON_FAILURE]" first line declares it, rest is evidence
 *   refused_turn_error(result, final)  -- every attempt refused before it ran, and no marker already spoke
 */
#ifndef SCHEDULER_TURN_VERDICT_H
#define SCHEDULER_TURN_VERDICT_H

#include "slermes_json.h"

#define STV_FAILURE_MARKER "[CRON_FAILURE]"
#define STV_DEFAULT_ERROR  "Cron agent reported failure."
#define STV_REFUSED_ERROR                                                                                    \
    "Every tool call in this run was refused before it ran "                                                 \
    "(by a plugin, guardrail, scope, terminal guard or approval policy); no work was done."

/* Optional[str] -- returns a malloc'd string, or NULL when the text does not declare a failure. */
char *stv_cron_failure_marker_error(const char *text);

/* Optional[str] -- returns a malloc'd string, or NULL when the turn is not (refused) failed. When the reference would
 * raise (`attempted <= 0` on a non-number raises TypeError), *raise_type is set to "TypeError" and NULL is returned. */
char *stv_refused_turn_error(const json_t *result, const char *final_response, const char **raise_type);

#endif /* SCHEDULER_TURN_VERDICT_H */
