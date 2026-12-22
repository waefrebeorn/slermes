/* slermes_state_db.h — faithful C11 port of the session/state surface of
 * slermes_state.py (the SessionDB class), backed by the real sqlite state.db
 * schema (sessions + messages + session_model_usage). This is the stack that
 * the agent loop, session listing, resume, compression, and analytics all
 * read/write through — the single source of truth for session state in C.
 *
 * Every method here is a byte-faithful mirror of its Python counterpart's
 * SQL + control flow. Implemented in src/persistence/sqlite_state/ over the
 * vendored sqlite3 (lib/libdb/sqlite3.c). Opaque handle; no god headers.
 */

#ifndef SLERMES_SLERMES_STATE_DB_H
#define SLERMES_SLERMES_STATE_DB_H

#include <stdbool.h>
#include <time.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct slermes_state_db slermes_state_db_t;

/* Open (and ensure schema for) the state.db at *path* (mirror of SessionDB's
 * sqlite init: sessions + messages + session_model_usage + schema_version).
 * Returns NULL on failure. */
slermes_state_db_t *slermes_state_db_open(const char *path);
bool slermes_state_apply_telegram_topic_migration(slermes_state_db_t *db);
void slermes_state_db_close(slermes_state_db_t *db);

/* ── Session lifecycle ──────────────────────────────────────────────────
 * PoP: create_session @ slermes_state.py:create_session
 * Insert (INSERT OR IGNORE) a session row; returns the id. */
bool slermes_state_create_session(slermes_state_db_t *db, const char *session_id,
                                 const char *source);

/* PoP: end_session @ slermes_state.py:end_session
 * Set ended_at/end_reason only when not already ended (first writer wins). */
bool slermes_state_end_session(slermes_state_db_t *db, const char *session_id,
                              const char *end_reason);

/* PoP: set_session_archived @ slermes_state.py:set_session_archived */
bool slermes_state_set_session_archived(slermes_state_db_t *db,
                                       const char *session_id, bool archived);

/* PoP: get_session @ slermes_state.py:get_session
 * Returns malloc'd JSON object string of the session row, or NULL when
 * absent. Caller frees. */
char *slermes_state_get_session(slermes_state_db_t *db, const char *session_id);

/* Test/lifecycle helper: link a child session under a parent and mark it
 * ended with a compression reason (mirrors Python's compression-rotation
 * UPDATE sessions SET parent_session_id=?, end_reason=?, ended_at=?). */
bool slermes_state_link_child(slermes_state_db_t *db, const char *child_id,
                             const char *parent_id, const char *end_reason);

/* Test/lifecycle helper: set a session's model_config JSON (mark delegate/
 * branch children that the compression walk must exclude). */
bool slermes_state_set_model_config(slermes_state_db_t *db, const char *session_id,
                                   const char *model_config_json);

/* PoP: get_session_model_config_value @ slermes_state.py:get_session_model_config_value
 * Read one key out of the session's model_config JSON. Returns the JSON-encoded
 * value string (caller frees), or strdup(default_json) when absent/error. */
char *slermes_state_get_session_model_config_value(slermes_state_db_t *db,
                                                  const char *session_id,
                                                  const char *key,
                                                  const char *default_json);

/* PoP: patch_session_model_config @ slermes_state.py:patch_session_model_config
 * Merge patch_json into the existing model_config JSON (top-level keys only). */
bool slermes_state_patch_session_model_config(slermes_state_db_t *db,
                                             const char *session_id,
                                             const char *patch_json);

/* ── Message append / read ──────────────────────────────────────────────
 * PoP: append_message @ slermes_state.py:append_message
 * Appends a message row and bumps message_count (and tool_call_count when
 * role is 'tool' or tool_calls present). Returns the new row id, or -1. */
long long slermes_state_append_message(slermes_state_db_t *db,
                                      const char *session_id,
                                      const char *role,
                                      const char *content,
                                      const char *tool_name,
                                      const char *tool_call_id,
                                      int token_count);

/* PoP: get_messages_around @ slermes_state.py:get_messages_around
 * Returns a malloc'd JSON: {"window":[{id,role,content,...}],
 * "messages_before":N,"messages_after":M}. Empty window when the anchor is
 * not in the session. Caller frees. */
char *slermes_state_get_messages_around(slermes_state_db_t *db,
                                       const char *session_id,
                                       long long around_message_id,
                                       int window);

/* PoP: get_anchored_view @ slermes_state.py:get_anchored_view
 * window + bookend_start + bookend_end (user/assistant filtered), anchor
 * always preserved. Returns malloc'd JSON. Caller frees. */
char *slermes_state_get_anchored_view(slermes_state_db_t *db,
                                     const char *session_id,
                                     long long around_message_id,
                                     int window, int bookend);

/* ── Lineage / resume ───────────────────────────────────────────────────
 * PoP: get_conversation_root @ slermes_state.py:get_conversation_root
 * Walk parent_session_id to the root; returns malloc'd id (caller frees). */
char *slermes_state_get_conversation_root(slermes_state_db_t *db,
                                         const char *session_id);

/* PoP: get_compression_tip @ slermes_state.py:get_compression_tip
 * Walk compression-continuation chain (children of compression-ended parents,
 * excluding branched/delegate/tool children) to the tip. Returns malloc'd id
 * (caller frees); returns strdup(session_id) when no continuation. */
char *slermes_state_get_compression_tip(slermes_state_db_t *db,
                                       const char *session_id);

/* PoP: resolve_resume_session_id @ slermes_state.py:resolve_resume_session_id
 * Compression-tip first, then walk forward to the descendant with the most
 * recent messages (depth cap 32). Returns malloc'd id (caller frees). */
char *slermes_state_resolve_resume_session_id(slermes_state_db_t *db,
                                             const char *session_id);

/* PoP: get_compression_lineage @ slermes_state.py:get_compression_lineage
 * Compression-only chain root->tip. Returns malloc'd JSON array (caller frees). */
char *slermes_state_get_compression_lineage(slermes_state_db_t *db,
                                           const char *session_id);

/* PoP: get_messages_as_conversation @ slermes_state.py:get_messages_as_conversation
 * Active messages in id order as a JSON array of {role,content} rows. Returns
 * malloc'd JSON (caller frees). include_inactive loads soft-deleted rows. */
char *slermes_state_get_messages_as_conversation(slermes_state_db_t *db,
                                                const char *session_id,
                                                bool include_inactive);

/* PoP: get_active_message_ids @ slermes_state.py:get_active_message_ids
 * Returns malloc'd array of active message row ids for the session.
 * Caller frees. *out_n = count. */
long long *slermes_state_get_active_message_ids(slermes_state_db_t *db,
                                               const char *session_id,
                                               int *out_n);

/* PoP: rewind_to_message @ slermes_state.py:rewind_to_message
 * Soft-delete all messages with id >= target (target becomes inactive too)
 * for audit; returns a malloc'd result JSON. Caller frees. */
char *slermes_state_rewind_to_message(slermes_state_db_t *db,
                                     const char *session_id,
                                     long long target_message_id);

/* ── Token counters ────────────────────────────────────────────────────
 * PoP: update_token_counts @ slermes_state.py:update_token_counts
 * absolute=false -> increment; absolute=true -> set. Ensures the session row
 * exists first (INSERT OR IGNORE). */
bool slermes_state_update_token_counts(slermes_state_db_t *db,
                                      const char *session_id,
                                      long long input_tokens,
                                      long long output_tokens,
                                      long long cache_read_tokens,
                                      long long cache_write_tokens,
                                      long long reasoning_tokens,
                                      long long api_call_count,
                                      bool absolute);

/* ── Aux usage (delegates to the dedicated usage DB surface) ────────────
 * PoP: record_auxiliary_usage @ slermes_state.py:record_auxiliary_usage */
bool slermes_state_record_auxiliary_usage(slermes_state_db_t *db,
                                         const char *session_id,
                                         const char *task,
                                         const char *model,
                                         const char *billing_provider,
                                         const char *billing_base_url,
                                         long long input_tokens,
                                         long long output_tokens,
                                         long long cache_read_tokens,
                                         long long cache_write_tokens,
                                         long long reasoning_tokens,
                                         bool has_estimated_cost,
                                         double estimated_cost_usd);

/* ── Archive / pin / sweep / listing (slermes_state_archive.c) ───────────
 * PoP: set_session_pinned @ slermes_state.py:set_session_pinned
 * Like set_session_archived, flips the WHOLE compression lineage. */
bool slermes_state_set_session_pinned(slermes_state_db_t *db,
                                     const char *session_id, bool pinned);

/* PoP: archive_stale_sessions @ slermes_state.py:archive_stale_sessions
 * Archive lineage tips idle >= idle_days (latest message ts, fallback
 * started_at). Returns count archived; <=0 idle_days is a no-op. */
int slermes_state_archive_stale_sessions(slermes_state_db_t *db,
                                        double idle_days, bool exclude_pinned);

/* PoP: list_prune_candidates @ slermes_state.py:list_prune_candidates
 * Dry-run listing (oldest-first by last_active). archived_filter: -1 any,
 * 0 unarchived only, 1 archived only. Returns malloc'd JSON array. */
char *slermes_state_list_prune_candidates(slermes_state_db_t *db,
                                         double older_than_days,
                                         const char *source,
                                         bool require_ended,
                                         int archived_filter);

/* PoP: archive_sessions @ slermes_state.py:archive_sessions
 * Bulk-archive matches (whole lineage each). Returns matches count. */
int slermes_state_archive_sessions(slermes_state_db_t *db,
                                  double older_than_days, const char *source);

/* PoP: list_sessions_rich @ slermes_state.py:list_sessions_rich
 * last_active DESC ordering; hides archived (or shows only archived) and
 * compression-away roots. Returns malloc'd JSON array. */
char *slermes_state_list_sessions_rich(slermes_state_db_t *db,
                                      bool archived_only);

/* ── Alternation repair (slermes_state_repair.c) ─────────────────────────
 * Flat message record for repair_message_sequence. Strings are owned
 * (malloc'd) by the caller; the repair frees strings of merged/dropped
 * rows and compacts the array in place.
 *   tool_call_ids: for assistant rows, ";"-separated "id[,call_id]" entries
 *                  describing the turn's tool_calls (superset match #58168).
 *   tool_call_id:  for tool rows, the id the result answers.
 *   codex_items:   true when the row carries codex reasoning/message items
 *                  (codex interims are exempt from Pass 0 merging). */
typedef struct {
    char *role;               /* "user" | "assistant" | "tool" | ... */
    char *content;            /* plain-text content or NULL */
    char *tool_call_id;       /* tool rows */
    char *tool_call_ids;      /* assistant rows: ";"-joined id[,call_id] */
    char *finish_reason;      /* "incomplete", "verification_required", ... */
    char *reasoning_content;  /* thinking-provider reasoning or NULL */
    bool  codex_items;        /* codex_reasoning_items/codex_message_items */
} repair_msg_t;

/* PoP: repair_message_sequence @ agent/agent_runtime_helpers.py:repair_message_sequence
 * Three passes (merge assistant runs / drop orphan+duplicate tool results /
 * merge user runs). Compacts msgs in place, updates *count, returns number
 * of repairs. */
int slermes_state_repair_message_sequence(repair_msg_t *msgs, int *count);

/* ================================================================
 *  Compression locks + child publication (slermes_state_locks.c)
 * ================================================================ */

/* PoP: slermes_state_lock_holder_process_is_dead @ slermes_state.py:_compression_lock_holder_process_is_dead
 * True only when a structured "pid=<n>:..." holder's local PID is provably
 * gone (kill(pid,0) → ESRCH). Same-process / unstructured / doubt → false. */
bool slermes_state_lock_holder_process_is_dead(const char *holder);

/* PoP: slermes_state_try_acquire_compression_lock @ slermes_state.py:try_acquire_compression_lock
 * Atomic DELETE-expired/dead + INSERT OR IGNORE + SELECT-confirm inside one
 * BEGIN IMMEDIATE. True = caller owns the lock. */
bool slermes_state_try_acquire_compression_lock(slermes_state_db_t *db,
                                               const char *session_id,
                                               const char *holder,
                                               double ttl_seconds);

/* PoP: slermes_state_release_compression_lock @ slermes_state.py:release_compression_lock
 * Idempotent holder-checked DELETE. */
void slermes_state_release_compression_lock(slermes_state_db_t *db,
                                           const char *session_id,
                                           const char *holder);

/* PoP: slermes_state_refresh_compression_lock @ slermes_state.py:refresh_compression_lock
 * Extend lease iff holder still owns the row (holder column alone — a
 * starved-but-live owner past its own TTL must be able to revive). */
bool slermes_state_refresh_compression_lock(slermes_state_db_t *db,
                                           const char *session_id,
                                           const char *holder,
                                           double ttl_seconds);

/* PoP: slermes_state_get_compression_lock_holder @ slermes_state.py:get_compression_lock_holder
 * Current non-expired holder (malloc'd) or NULL. */
char *slermes_state_get_compression_lock_holder(slermes_state_db_t *db,
                                               const char *session_id);

/* PoP: slermes_state_find_live_compression_child @ slermes_state.py:find_live_compression_child
 * Unique live direct child id (malloc'd) of a compression-ended parent, or
 * NULL when the parent is live / reason differs / 0 or 2+ candidates. */
char *slermes_state_find_live_compression_child(slermes_state_db_t *db,
                                               const char *parent_session_id);

/* PoP: slermes_state_publish_compression_child @ slermes_state.py:publish_compression_child
 * One transaction: lease check, child row inheriting parent routing/origin
 * columns, compacted handoff insert, parent close (end_reason='compression').
 * Returns 0 on success; negative code (-2 lease lost, -3 parent missing,
 * -4 parent already ended, -5 empty handoff, -6/-7/-8 SQL) on rollback. */
int slermes_state_publish_compression_child(slermes_state_db_t *db,
                                           const char *parent_session_id,
                                           const char *child_session_id,
                                           const char *source,
                                           const char *messages_json,
                                           const char *model,
                                           const char *model_config_json,
                                           const char *system_prompt,
                                           const char *cwd,
                                           const char *profile_name,
                                           const char *compression_lock_holder,
                                           bool require_compression_lease);

/* ── Session title / read-state / resume-safety / usage (SessionDB methods) ──
 * PoP: _title_rank @ slermes_state.py:SessionDB._title_rank
 * Rank a stored title_source {derived:0, llm:1, user:2}; NULL -> user(2). */
int slermes_state_title_rank(const char *source);

/* PoP: set_auto_title @ slermes_state.py:SessionDB.set_auto_title
 * Write an automatic title (source derived|llm) honoring provenance
 * precedence; returns True only when the title was actually written. */
bool slermes_state_set_auto_title(slermes_state_db_t *db, const char *session_id,
                                 const char *title, const char *source);

/* PoP: get_session_title_source @ slermes_state.py:SessionDB.get_session_title_source
 * Provenance of a session's title (malloc'd) or NULL when untitled/absent. */
char *slermes_state_get_session_title_source(slermes_state_db_t *db,
                                            const char *session_id);

/* PoP: set_session_title_source @ slermes_state.py:SessionDB.set_session_title_source
 * Overwrite provenance (keep title text) where title IS NOT NULL. */
bool slermes_state_set_session_title_source(slermes_state_db_t *db,
                                           const char *session_id,
                                           const char *source);

/* PoP: set_session_read @ slermes_state.py:SessionDB.set_session_read
 * Stamp the whole compression lineage with a last_read_at watermark
 * (now when read=True, 0 when read=False). */
bool slermes_state_set_session_read(slermes_state_db_t *db, const char *session_id,
                                   bool read);

/* PoP: session_unread @ slermes_state.py:SessionDB.session_unread
 * Derive unread from a session row's watermark + activity. */
bool slermes_state_session_unread(const char *session_row_json);

/* PoP: get_resume_message_count @ slermes_state.py:SessionDB.get_resume_message_count
 * COUNT(*) active messages across the session lineage. */
long long slermes_state_get_resume_message_count(slermes_state_db_t *db,
                                                const char *session_id);

/* PoP: assert_resume_safe @ slermes_state.py:SessionDB.assert_resume_safe
 * Count safe when under max_messages; -1 when over (raise equiv); -2 when
 * max<0 (ValueError); 0 when max==0 (guard disabled). */
long long slermes_state_assert_resume_safe(slermes_state_db_t *db,
                                          const char *session_id,
                                          long long max_messages);

/* PoP: assert_export_safe @ slermes_state.py:SessionDB.assert_export_safe
 * Same as assert_resume_safe but counts only the requested segment. */
long long slermes_state_assert_export_safe(slermes_state_db_t *db,
                                          const char *session_id,
                                          long long max_messages);

/* PoP: _is_explicit_fork_child_row @ slermes_state.py:SessionDB._is_explicit_fork_child_row
 * True when a session row is a branch/delegate/tool child (unkeyed by design). */
bool slermes_state_is_explicit_fork_child_row(const char *session_json);

/* PoP: find_pr_url_messages @ slermes_state.py:SessionDB.find_pr_url_messages
 * Tool results containing "/pull/" across the given sessions (malloc'd JSON). */
char *slermes_state_find_pr_url_messages(slermes_state_db_t *db,
                                        const char *session_ids_json);

/* PoP: patch_session_model_config @ slermes_state.py:SessionDB.patch_session_model_config
 * Merge patch into a session's model_config (None value deletes key). */
bool slermes_state_patch_session_model_config(slermes_state_db_t *db,
                                             const char *session_id,
                                             const char *patch_json);

/* PoP: get_session_model_config_value @ slermes_state.py:SessionDB.get_session_model_config_value
 * Read one key out of model_config (malloc'd serialized or default). */
char *slermes_state_get_session_model_config_value(slermes_state_db_t *db,
                                                  const char *session_id,
                                                  const char *key,
                                                  const char *default_str);

/* PoP: usage_totals @ slermes_state.py:SessionDB.usage_totals
 * Sum tokens + spend across sessions (malloc'd {"tokens","cost_usd"} JSON). */
char *slermes_state_usage_totals(slermes_state_db_t *db,
                                long long min_message_count,
                                int include_archived);

/* PoP: find_orphaned_gateway_sessions @ slermes_state.py:SessionDB.find_orphaned_gateway_sessions
 * Message-bearing unkeyed rows + adoption verdicts (malloc'd JSON array). */
char *slermes_state_find_orphaned_gateway_sessions(slermes_state_db_t *db,
                                                  double max_gap_s);

/* PoP: adopt_orphaned_gateway_session @ slermes_state.py:SessionDB.adopt_orphaned_gateway_session
 * Stamp orphan with donor's routing identity + retire donor. */
bool slermes_state_adopt_orphaned_gateway_session(slermes_state_db_t *db,
                                                 const char *orphan_id,
                                                 const char *donor_id);

/* PoP: reopen_orphaned_compression_session @ slermes_state.py:SessionDB.reopen_orphaned_compression_session
 * Reopen a compression parent only when no continuation + lease expired. */
bool slermes_state_reopen_orphaned_compression_session(slermes_state_db_t *db,
                                                      const char *session_id);

/* PoP: collect_state_db_stats @ slermes_state.py:collect_state_db_stats
 * Best-effort read-only stats snapshot of a state.db (malloc'd JSON). */
char *slermes_state_collect_state_db_stats(const char *db_path);

#ifdef __cplusplus
}
#endif

/* ── Compression failure cooldown rows ────────────────────────────────── */
/* These live in slermes_state_misc.c but are declared here so the
 * conversation_compression port can call them through the opaque handle. */
char *slermes_state_get_compression_failure_cooldown_row(slermes_state_db_t *db,
                                                        const char *session_id);
int slermes_state_restore_compression_failure_cooldown_row(slermes_state_db_t *db,
                                                          const char *session_id,
                                                          const char *snapshot_json);
void slermes_state_record_compression_failure_cooldown(slermes_state_db_t *db,
                                                      const char *session_id,
                                                      double cooldown_until,
                                                      const char *error);
void slermes_state_clear_compression_failure_cooldown(slermes_state_db_t *db,
                                                     const char *session_id);

#endif /* SLERMES_SLERMES_STATE_DB_H */
