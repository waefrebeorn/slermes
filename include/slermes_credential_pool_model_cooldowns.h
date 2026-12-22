#ifndef SLERMES_CREDENTIAL_POOL_MODEL_COOLDOWNS_H
#define SLERMES_CREDENTIAL_POOL_MODEL_COOLDOWNS_H
/*
 * Public C API for the port of the *reader* half of
 * agent/credential_pool_model_cooldowns.py:
 *
 *   account_window_spent        (:49-51)
 *   usage_allowance_spent       (:54-61)
 *   first_429_rotates           (:64-69)
 *   _reset_outlasts_live_wait   (:82-87)
 *   _idle_sibling               (:72-79)
 *
 * plus the module constants they read:
 *   ACCOUNT_WIDE_PLAN_WINDOWS        (:27)
 *   _USAGE_LIMIT_REASON_TOKENS       (:29)
 *   _USAGE_LIMIT_MESSAGE_TOKENS      (:30)
 *   LIVE_RETRY_WAIT_CAP_S            (agent/retry_utils.py:179)
 *
 * The writer half of the same module (pool_failure_reason, model_cooldown_until,
 * merge_model_cooldowns, the CredentialPoolModelCooldownMixin methods) is ported
 * in the same translation unit as the w20_credential_86c0f9 area; _idle_sibling
 * calls that real port of model_cooldown_until rather than restating it.
 *
 * ── boundary decisions ────────────────────────────────────────────────────
 * _parse_absolute_timestamp (:18, agent/credential_pool_timestamps.py:9):
 *   NOT seamed and NOT re-ported. The repo already ships a faithful, measured
 *   port of that exact def -- credtstamp_parse_absolute_timestamp
 *   (src/agent/credential_pool_timestamps.c, gate `credtstamp`). A seam here
 *   would delete the behaviour from the measurement and a second port would be
 *   a twin, so this module calls the existing symbol.
 *
 * time.time() is a seam: every entry point takes `now` (seconds since epoch) as
 * an argument instead of reading the clock. Upstream reads the clock once in
 * _reset_outlasts_live_wait (:87) and once per model_cooldown_until (:118); with
 * one `now` argument those readings coincide, which is exact for a frozen clock
 * and is the only way a differential fixture can state an expected value.
 *
 * pool.entries() is a seam: `pool` arrives as cpmc_pool_t { entries, self } and
 * the call is made LAZILY, only where upstream makes it -- inside _idle_sibling,
 * i.e. only when first_429_rotates' first two disjuncts are false. A callback
 * keeps that short-circuit measurable (a case where the seam is never consulted
 * must not consult it in C either).
 *
 * Domain: string operands are ASCII (str.lower() is Unicode-aware upstream; the
 * fixture never feeds a non-ASCII case). error_context is a dict or None.
 */
#include <stdbool.h>

#include "slermes_json.h"

/* ACCOUNT_WIDE_PLAN_WINDOWS = frozenset({"five_hour", "seven_day"})
 * (credential_pool_model_cooldowns.py:27): `five_hour` and `seven_day` cap the
 * whole account; a family claim (`seven_day_opus`) caps one model family. */
extern const char *const cpmc_account_wide_plan_windows[];
#define CPMC_ACCOUNT_WIDE_PLAN_WINDOWS_LEN 2

/* _USAGE_LIMIT_REASON_TOKENS (:29) -- matched as substrings of reason.lower(). */
extern const char *const cpmc_usage_limit_reason_tokens[];
#define CPMC_USAGE_LIMIT_REASON_TOKENS_LEN 2

/* _USAGE_LIMIT_MESSAGE_TOKENS (:30) -- matched as substrings of message.lower(). */
extern const char *const cpmc_usage_limit_message_tokens[];
#define CPMC_USAGE_LIMIT_MESSAGE_TOKENS_LEN 2

/* LIVE_RETRY_WAIT_CAP_S = 60.0 (agent/retry_utils.py:179): a wait longer than
 * this is one a person feels. _reset_outlasts_live_wait compares STRICTLY. */
#define CPMC_LIVE_RETRY_WAIT_CAP_S 60.0

/* STATUS_DEAD / STATUS_EXHAUSTED (agent/credential_pool.py:88, :83): a benched
 * credential is not an idle sibling. */
#define CPMC_STATUS_DEAD "dead"
#define CPMC_STATUS_EXHAUSTED "exhausted"

/* `pool` as the policy sees it: the only member used here is entries(). The
 * callee owns the array it returns (json_free() it). */
typedef struct cpmc_pool {
    json_t *(*entries)(void *self);
    void *self;
} cpmc_pool_t;

/* The 429 names a spent account-wide plan window: no model on the credential is
 * served. (Family claims -- `seven_day_opus` -- are NOT account-wide.) */
bool cpmc_account_window_spent(const json_t *error_context);

/* The error says an allowance is spent: any rejected plan window, a
 * usage-limit reason code, or a usage-limit message. */
bool cpmc_usage_allowance_spent(const json_t *error_context);

/* The provider's reset is further out than a live retry waits. */
bool cpmc_reset_outlasts_live_wait(const json_t *error_context, double now);

/* Another entry, on a different key, neither benched nor cooling down for
 * `model`. `model` NULL/"" means "any active cooldown blocks" (:116-117). */
bool cpmc_idle_sibling(const cpmc_pool_t *pool, const json_t *failed,
                       const json_t *model, double now);

/* Rotate on the first 429 instead of retrying the same credential: the
 * allowance is spent, or the reset outlasts a live wait AND an idle sibling can
 * take over. A sole credential keeps its one retry (#147070). */
bool cpmc_first_429_rotates(const json_t *error_context, const cpmc_pool_t *pool,
                            const json_t *failed, const json_t *model, double now);

#endif /* SLERMES_CREDENTIAL_POOL_MODEL_COOLDOWNS_H */
