/**
 * @file slermes_matrix_catch_up.h
 * @brief Matrix opt-in startup replay (catch-up) — pure C11 port of
 *        plugins/platforms/matrix/adapter_catch_up.py.
 *
 * The reference module decides whether a Matrix adapter replays the messages it
 * missed while the gateway was offline. Only the PURE, synchronously testable
 * half is ported here: the window resolution, the checkpoint reader, the own-join
 * guard, the replay selector, the rate-limit / cursor-rejection classifiers and
 * the MatrixCatchUp state machine (window, exemptions, startup-grace drop counts,
 * E2EE backlog, prepare_store arming).
 *
 * The `async` half (initial_sync / _since_sync, adapter_catch_up.py:196-238) and
 * persistent_sync_store (:11-44, needs mautrix.client.state_store) are NOT ported
 * and are NOT faked — see the TODO block at the bottom of adapter_catch_up.c.
 *
 * Every collaborator (checkpoint text read, checkpoint unlink, persistent store
 * construction) enters through the ONE universal seam
 * hmcu_call(ctx, name, args); the differential harness wires it to a recording
 * stub fed the case's scripted results and the oracle installs stubs that emit
 * the identical {"name","args","ret"} events. logger.* calls are RECORDED
 * (rendered text, ret null) rather than scripted: logging never fails.
 *
 * Representation contract (shared with tests/oracle_matrix_catch_up.py):
 *  - NULL json_t* == Python None; a JSON_NULL node is a real null VALUE.
 *  - An exception is {"__raise__": cls, "message": str(exc)}.
 *  - A scripted exception argument is {"type": "<ClassName>", "attrs": {...}}.
 *  - logger.* seams record the RENDERED message {"message": "<fmt % args>"}.
 *  - A set result is emitted as a sorted array.
 *  - Non-finite numbers ride libjson's "Infinity"/"-Infinity"/"NaN" spelling,
 *    which both libjson and Python's json module parse.
 *
 * Scripted I/O (ctx->io) maps a seam name to either a plain result, a
 * call-order LIST of results, or {"__script__":true,"ret"|"raise":...}.
 * A missing or exhausted script is a fail-closed RuntimeError on both sides.
 * (logger.* is the one exception: a record, not a dependency.)
 */
#ifndef SLERMES_MATRIX_CATCH_UP_H
#define SLERMES_MATRIX_CATCH_UP_H

#include "slermes_json.h"

#include <stdbool.h>
#include <stddef.h>

typedef struct hmcu_ctx {
    json_t       *state;    /* state-machine echo (owned by the harness)   */
    const json_t *io;       /* scripted seam results (borrowed)            */
    json_t       *cursors;  /* per-seam call cursors (owned by the harness) */
    json_t       *trace;    /* ordered seam events {"name","args","ret"}   */
} hmcu_ctx_t;

/* ── pure helpers ─────────────────────────────────────────────────────── */

/* resolve_catch_up_window(extra) -> int in [0, 86400] */
json_t *hmcu_resolve_catch_up_window(hmcu_ctx_t *ctx, const json_t *args);

/* load_since(store_dir, user_id) -> null | {"token": str, "saved_at": number} */
json_t *hmcu_load_since(hmcu_ctx_t *ctx, const json_t *args);

/* _joined_since_checkpoint(event, user_id, saved_at) -> bool */
json_t *hmcu_joined_since_checkpoint(hmcu_ctx_t *ctx, const json_t *args);

/* select_catch_up_ids(sync_data, startup_ts, window, cap=20, saved_at, user_id)
 * -> sorted array of event ids */
json_t *hmcu_select_catch_up_ids(hmcu_ctx_t *ctx, const json_t *args);

/* _rate_limited(exc) -> bool */
json_t *hmcu_rate_limited(hmcu_ctx_t *ctx, const json_t *args);

/* _cursor_rejected(exc) -> bool */
json_t *hmcu_cursor_rejected(hmcu_ctx_t *ctx, const json_t *args);

/* module constants: {"no_grace_skips":[n,oldest,newest], "retry_delays":[...]} */
json_t *hmcu_constants(hmcu_ctx_t *ctx, const json_t *args);

/* ── MatrixCatchUp state machine ──────────────────────────────────────── */

json_t *hmcu_init(hmcu_ctx_t *ctx, const json_t *args);
json_t *hmcu_start_connect(hmcu_ctx_t *ctx, const json_t *args);
json_t *hmcu_take_exemption(hmcu_ctx_t *ctx, const json_t *args);
json_t *hmcu_count_skip(hmcu_ctx_t *ctx, const json_t *args);
json_t *hmcu_report_initial_sync(hmcu_ctx_t *ctx, const json_t *args);
json_t *hmcu_flush_backlog(hmcu_ctx_t *ctx, const json_t *args);
json_t *hmcu_log_skips(hmcu_ctx_t *ctx, const json_t *args);
json_t *hmcu_prepare_store(hmcu_ctx_t *ctx, const json_t *args);

#endif /* SLERMES_MATRIX_CATCH_UP_H */
