/*
 * update_receipt.h — C11 port of slermes_cli/update_receipt.py
 *
 * Structured update receipts (<SLERMES_HOME>/logs/update_receipts/) +
 * post-update fleet version verification. Every public entry point is
 * exception-swallowing by construction; the module singleton gives the
 * updater exactly-once finalization.
 */
#ifndef SLERMES_UPDATE_RECEIPT_H
#define SLERMES_UPDATE_RECEIPT_H

#include "slermes_json.h"
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* UpdateReceipt @ slermes_cli/update_receipt.py:UpdateReceipt */
typedef struct update_receipt update_receipt_t;

/* __init__ @ UpdateReceipt.__init__ */
update_receipt_t *update_receipt_new(void);
void update_receipt_free(update_receipt_t *receipt);

/* step / skip / gateway_restart_result / finalize methods. */
void update_receipt_step(update_receipt_t *r, const char *name, int ok,
                         const char *detail);
void update_receipt_skip(update_receipt_t *r, const char *name,
                         const char *reason);
void update_receipt_gateway_restart_result(
    update_receipt_t *r, json_t *restarted_services,
    json_t *relaunched_profiles, json_t *externally_supervised_profiles,
    const long *killed_pids, size_t killed_n, const char **failed_units,
    size_t failed_n, int incomplete, const char *phase_error);
void update_receipt_finalize(update_receipt_t *r, const char *outcome);

/* The receipt's data object (borrowed). */
json_t *update_receipt_data(update_receipt_t *r);

/* Module singleton accessors used by record_* wrappers. */
update_receipt_t *update_receipt_current(void);
void update_receipt_set_current(update_receipt_t *r);

/* _receipt_dir — malloc'd <home>/logs/update_receipts. Caller frees. */
char *update_receipt_dir(void);

/* begin_update_receipt / record_step / record_skip / record_gateway_restart
 * — never raise; no-op without an active receipt. */
void begin_update_receipt(void);
void record_step(const char *name, int ok, const char *detail);
void record_skip(const char *name, const char *reason);
void record_gateway_restart(json_t *restarted_services,
                            json_t *relaunched_profiles,
                            json_t *externally_supervised_profiles,
                            const long *killed_pids, size_t killed_n,
                            const char **failed_units, size_t failed_n,
                            int incomplete, const char *phase_error);

/* finalize_update_receipt — persist + pop the singleton. Returns a malloc'd
 * written path or NULL. Exactly-once via the popped singleton. */
char *finalize_update_receipt(const char *outcome, json_t *fleet,
                              const char *stop_reason);

/* finalize_pending_update_receipt — command-boundary safety net. exit_code:
 * 0 or -1 → success; 2 → refused; else failed. -1 means None. */
char *finalize_pending_update_receipt(int exit_code, const char *stop_reason);

/* _prune_old_receipts @ ...:_prune_old_receipts — keep last N=20. */
void prune_old_receipts(const char *directory);

/* read_latest_receipt — parsed latest.json dict, or NULL. Caller frees. */
json_t *read_latest_receipt(void);

/* collect_fleet_versions — one entry per live profile gateway:
 * {profile, pid, code_sha, code_version, state[, source]}. Caller frees. */
json_t *collect_fleet_versions(void);

/* print_fleet_version_matrix — prints matrix; returns 1 when any STALE. */
int print_fleet_version_matrix(json_t *fleet);

/* ===========================================================================
 * New API — hermes_cli/update_receipt.py (59-gap list). C has no contextvars,
 * so scope is an explicit begin/end pair; the receipt store mirrors the root
 * home and the active profile, with .pm-write.lock as pm.receipt's lock.
 * =========================================================================== */

typedef int (*ur_settle_discharges)(const json_t *receipt, void *ud);

int update_receipt_scope_begin(void);
void update_receipt_scope_end(void);
int update_receipt_scope(void (*body)(void *), void *arg);
int update_receipt_adopt_terminal_receipt(const json_t *data);
int update_receipt_committed_success(void);
char *update_receipt_current_correlation_id(void);
json_t *update_receipt_code_identity(int refresh);
int update_receipt_stage(update_receipt_t *r, const char *name, const char *outcome,
                         const json_t *facts);
int update_receipt_fact(update_receipt_t *r, const char *key, const json_t *value);
int update_receipt_followup(update_receipt_t *r, const char *step, const char *reason);
json_t *update_receipt_receipt_dirs(void);
json_t *update_receipt_mirror_dirs(const char *primary);
int update_receipt_is_update_receipt(const json_t *record);
int update_receipt_latest_matches_update(const json_t *current_latest,
                                         const char *update_id, int legacy_match);
json_t *update_receipt_newest_valid(json_t *paths, int update_receipt_only);
char *update_receipt_run_filename(const char *directory, const json_t *data);
json_t *update_receipt_read_run_record(const char *update_id, char **out_path);
void update_receipt_stamp_boot_identity(json_t *record, long pid, double create_time,
                                        const char *boot_key);
int update_receipt_matches_this_process(double create_time, double boot);
int update_receipt_owner_alive(const json_t *record);
json_t *update_receipt_reconcile_interrupted_runs(void);
int update_receipt_begin_ex(const json_t *previous, const char *correlation_id);
void update_receipt_persist_running_receipt(void);
int update_receipt_persist_running(const json_t *data);
char *update_receipt_resume_run_record(void);
char *update_receipt_finalize_interrupted(const char *stop_reason, int exit_code);
void update_receipt_record_build_stage(const json_t *followups);
void update_receipt_record_followup(const char *step, const char *reason,
                                    const char *retry);
void update_receipt_record_user_action(const char *step, const char *reason);
void update_receipt_amend_terminal_followup(const char *update_id, const char *step,
                                            const char *reason);
void update_receipt_owe_followup(const char *update_id, const char *step,
                                const char *reason, const char *retry);
void update_receipt_record_stage(const char *name, const char *outcome,
                                const json_t *facts);
void update_receipt_record_fact(const char *key, const json_t *value);
void update_receipt_record_stop_reason(const char *reason);
char *update_receipt_git_output_stop_class(const char *output,
                                           const char *const *argv, int returncode);
char *update_receipt_git_error_stop_class(const char *stderr_text,
                                          const char *const *argv, int returncode);
char *update_receipt_started_by_handoff_partner(void);
void update_receipt_record_stop_without_receipt(const char *reason,
                                                const char *outcome);
int update_receipt_collection_enabled_now(void);
int update_receipt_consent_reader_importable(void);
int update_receipt_bare_collection_enabled(void);
json_t *update_receipt_metric_receipt(const json_t *data);
void update_receipt_park_metric_receipt(const json_t *data, int enabled);
void update_receipt_publish_shared_metrics(const json_t *data);
json_t *update_receipt_finalized_receipt(const char *update_id);
json_t *update_receipt_read_receipt_for_action(const char *action_id);
json_t *update_receipt_profile_homes(void);
json_t *update_receipt_socket_identity(const char *home, long *out_pid);
char *update_receipt_code_root_for_path(const char *raw);
char *update_receipt_updater_code_root(void);
char *update_receipt_gateway_code_root(long pid, const char *home);
int update_receipt_row_is_external(const json_t *row);
json_t *update_receipt_fleet_row(const char *profile, long pid, const char *code_sha,
                                const char *code_version, const char *expected_sha,
                                const char *state, const char *code_root,
                                const char *expected_root, const json_t *served_profiles,
                                const long *self_restart_pending, int pending_n);
json_t *update_receipt_collect_fleet_versions_ex(const int *pre_restart_pids,
                                                 int pre_restart_n,
                                                 const long *self_restart_pending,
                                                 int pending_n);
int update_receipt_print_matrix(json_t *fleet);
json_t *update_receipt_load_settle_target(const char *directory, int *out_legacy);
int update_receipt_settle_latest_receipt_fleet(const json_t *fleet,
                                               ur_settle_discharges discharges, void *ud);
json_t *update_receipt_closed_run_record(const json_t *record);
json_t *update_receipt_read_latest(void);
void update_receipt_write_latest(const char *payload);
void update_receipt_write_update_pointers(const char *directory, const char *payload,
                                          const char *const *names);
void update_receipt_mirror_update_pointers(const char *primary, const char *payload);
int update_receipt_refresh_update_pointers_locked(const char *directory,
                                                  const char *payload,
                                                  const char *update_id,
                                                  int legacy_match,
                                                  int write_update_pointer);
int update_receipt_refresh_mirror_pointers(const char *primary, const char *payload,
                                           const char *update_id, int legacy_match,
                                           int write_update_pointer);
void update_receipt_record(const char *method, const char *what,
                           const json_t *args);

#ifdef __cplusplus
}
#endif

#endif /* SLERMES_UPDATE_RECEIPT_H */
