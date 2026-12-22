/* turn_tool_tally.h — port of agent/turn_tool_tally.py.
 *
 * PoP: turn_tool_tally @ agent/turn_tool_tally.py
 *
 * Positive refusal evidence, bound to the attempt's original turn. The tally lives on the agent object as
 * `_turn_tool_tally = {"attempted": int, "refused": int, "refused_names": [str]}`; `export` copies it onto the
 * result as tool_calls_attempted / tool_calls_refused / tool_calls_refused_names, which is exactly what
 * cron/scheduler_turn_verdict.refused_turn_error then reads.
 */
#ifndef TURN_TOOL_TALLY_H
#define TURN_TOOL_TALLY_H

#include "slermes_json.h"

#define TTT_TALLY_KEY   "_turn_tool_tally"
#define TTT_MAX_RESULT  65536
#define TTT_MAX_NAMES   5

/* agent._turn_tool_tally = {"attempted": 0, "refused": 0, "refused_names": []} */
json_t *ttt_reset(json_t *agent);

/* Returns the tally object (borrowed from *agent*) or NULL outside a turn. */
json_t *ttt_tally_of(const json_t *agent);

/* Books one non-refusal attempt; returns the tally or NULL outside a turn. */
json_t *ttt_count_attempt(json_t *agent);

/* Copies the tally onto a dict result when attempted > 0; returns the result (same node) for chaining. */
json_t *ttt_export(json_t *agent, json_t *result);

/* `name != "terminal"` ... the terminal guards' blocked envelope. */
int ttt_guard_refused(const char *name, const json_t *result);

/* One tracked step: count the attempt, then book a refusal when state.blocked or the guard says so. */
json_t *ttt_tracked_step(json_t *agent, const char *function_name, const json_t *state);

#endif /* TURN_TOOL_TALLY_H */
