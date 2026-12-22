/* run_turn_context_overflow.h — the gateway's ONE "this failed turn is a context overflow" verdict.
 *
 * PoP: run_turn_context_overflow @ gateway/run_turn_context_overflow.py
 *
 * Transcript persistence (the no-grow skip) and the failed-reply rewrite both ask this predicate. An exception that
 * escaped the turn carries no stamp, so the gateway classifies it itself without the agent's provider/model context.
 */
#ifndef RUN_TURN_CONTEXT_OVERFLOW_H
#define RUN_TURN_CONTEXT_OVERFLOW_H

#include "slermes_json.h"

#define CTV_MAX_HISTORY 100000

/* The four detectors the reference imports; each is a seam so a gate can script them. */
typedef struct {
    int (*is_output_cap_error)(const char *text, void *ud);
    /* 1 when the text quotes an available output-token budget (the reference's `is not None`). */
    int (*parse_available_output_tokens)(const char *text, double *out, void *ud);
    double (*estimate_messages_tokens_rough)(const json_t *history, void *ud);
    /* Returns a FailoverReason VALUE, or NULL when classification raised (the reference's except path). */
    const char *(*classify_reason)(const char *text, double approx_tokens, long num_messages, void *ud);
    void *ud;
} ctv_io_t;

int ctv_is_context_pressure_reason(const char *reason);
int ctv_overflow_verdict(const char *reason, const char *err_lower, long history_len);
int ctv_is_context_overflow_failure_result(const json_t *agent_result, long history_len);
int ctv_is_context_overflow_exception(const char *error_text, const json_t *history,
                                      const json_t *last_prompt_tokens, const ctv_io_t *io);

#endif /* RUN_TURN_CONTEXT_OVERFLOW_H */
