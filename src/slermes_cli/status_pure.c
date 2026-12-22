/*
 * port_cli_status_pure.c - Pure formatting helpers from cli.py.
 *
 * Faithful ports of the deterministic, I/O-free static helpers:
 *   - _status_bar_goal_segment(snapshot) -> str
 *   - _fmt_stash_age(stashed_at, now)    -> str
 *
 * Both are @staticmethod-style pure functions on cli.py used by the TUI
 * status bar and the prompt-stash panel. They take plain data (a dict
 * snapshot / a monotonic timestamp) and return plain strings - no globals,
 * no I/O - so they oracle cleanly against live Python.
 */

#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
#include "port_cli_status_pure.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "libjson/json.h"

/* -- _status_bar_goal_segment ----------------------------------  */
/* PoP: goal_active @ slermes_cli/cli_status_bar_mixin.py:_status_bar_goal_segment  */
/* Returns the "⊙ goal 3/20" segment, or "" when no goal is active.
 * snapshot is a JSON object with optional keys goal_active (bool),
 * goal_turns_used (int), goal_max_turns (int). Caller frees. */
char *cli_status_goal_segment(const char *snapshot_json)
{
    if (!snapshot_json) return strdup("");

    char *err = NULL;
    json_t *snap = json_parse(snapshot_json, &err);
    if (err) { free(err); }
    if (!snap || snap->type != JSON_OBJECT) {
        if (snap) json_free(snap);
        return strdup("");
    }

    /* if not snapshot.get("goal_active"): return "" -- Python truthiness, so a nonzero number or a non-empty
     * string counts as active. Testing only for a JSON bool made an integer 1 (a snapshot nested through
     * json.loads of a serialised state file) report no goal at all. */
    json_t *ga = json_obj_get(snap, "goal_active");
    bool active = false;
    if (ga) {
        switch (ga->type) {
        case JSON_BOOL:   active = ga->bool_val; break;
        case JSON_NUMBER: active = ga->num_val != 0.0; break;
        case JSON_STRING: active = ga->str_val && *ga->str_val; break;
        default:          active = ga->type != JSON_NULL; break;
        }
    }
    if (!active) {
        json_free(snap);
        return strdup("");
    }

    /* used = snapshot.get("goal_turns_used") or 0
     * max  = snapshot.get("goal_max_turns")  or 0 */
    long used = 0, max_turns = 0;
    json_t *u = json_obj_get(snap, "goal_turns_used");
    if (u && u->type == JSON_NUMBER) used = (long)u->num_val;
    json_t *m = json_obj_get(snap, "goal_max_turns");
    if (m && m->type == JSON_NUMBER) max_turns = (long)m->num_val;

    char buf[64];
    if (max_turns) {
        /* f"⊙ goal {used}/{max_turns}" */
        snprintf(buf, sizeof(buf), "⊙ goal %ld/%ld", used, max_turns);
    } else {
        snprintf(buf, sizeof(buf), "⊙ goal");
    }
    json_free(snap);
    return strdup(buf);
}

/* -- _fmt_stash_age --------------------------------------------  */
/* PoP: cli_status_fmt_stash_age @ slermes_cli/cli_status_bar_mixin.py:_fmt_stash_age  */
/* Human-readable age for a stash entry, given seconds-since-stash.
 * stashed_at is a time.monotonic() value and now_mono is the caller's
 * current monotonic clock; the delta is what matters. Caller frees. */
char *cli_status_fmt_stash_age(double stashed_at, double now_mono)
{
    /* secs = int(now_monotonic() - stashed_at) */
    double delta = now_mono - stashed_at;
    if (delta < 0) delta = 0;
    long secs = (long)delta;

    char buf[64];
    if (secs < 10) {
        snprintf(buf, sizeof(buf), "just now");
    } else if (secs < 90) {
        snprintf(buf, sizeof(buf), "%lds ago", secs);
    } else {
        long mins = secs / 60;
        if (mins < 60) {
            snprintf(buf, sizeof(buf), "%ld min ago", mins);
        } else {
            snprintf(buf, sizeof(buf), "%ldh ago", mins / 60);
        }
    }
    return strdup(buf);
}

/* ── Fixture-shaped status port (batch 37) ─────────────────────────── */

/* PoP: st37_estop_status_line_json @ slermes_cli/status.py:_estop_status_line */
/* fx = {"state": {"reason": any}|null, "import_fails": bool} → line or "null" */
char *st37_estop_status_line_json(const json_t *fx) {
    const json_t *iv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "import_fails") : NULL;
    if (iv && iv->type == JSON_BOOL && iv->bool_val) return strdup("null");
    const json_t *state = fx ? json_obj_get(fx, "state") : NULL;
    if (!state || state->type == JSON_NULL) return strdup("null");
    const json_t *rv = state->type == JSON_OBJECT ? json_obj_get(state, "reason") : NULL;
    bool has_reason = rv && ((rv->type == JSON_STRING && rv->str_val && rv->str_val[0]) ||
                             rv->type == JSON_NUMBER || rv->type == JSON_BOOL);
    char reason_buf[1024];
    reason_buf[0] = '\0';
    if (has_reason) {
        if (rv->type == JSON_STRING) snprintf(reason_buf, sizeof(reason_buf), "%s", rv->str_val);
        else if (rv->type == JSON_NUMBER) snprintf(reason_buf, sizeof(reason_buf), "%lld", (long long)rv->num_val);
        else snprintf(reason_buf, sizeof(reason_buf), "%s", rv->bool_val ? "True" : "False");
    }
    char *out = NULL;
    if (has_reason) {
        asprintf(&out, "\xe2\x8f\xb8\xef\xb8\x8f  PAUSED (global emergency stop \xe2\x80\x94 reason: %s; `slermes resume` to lift)", reason_buf);
    } else {
        asprintf(&out, "\xe2\x8f\xb8\xef\xb8\x8f  PAUSED (global emergency stop; `slermes resume` to lift)");
    }
    return out;
}
