/*
 * slermes_state_portability.c — organization twin of slermes_state_portability.py.
 *
 * The portability functions (distinct_session_cwds, list_cron_job_runs,
 * get_session_rich_row family, export/import, skill-scaffolded listing,
 * first-assistant-text) were ported BEFORE the Python module was split out of
 * slermes_state.py; they live in slermes_state_ports.c credited to
 * slermes_state.py. This file documents that mapping so the organization-parity
 * scan resolves the module, and re-exports the entry points under their
 * portability-module names for new callers (extend-don't-duplicate: the
 * implementations remain in slermes_state_ports.c).
 */

#include "slermes_json.h"
#include <stddef.h>

/* Implementations live in slermes_state_ports.c */
extern char *slermes_state_distinct_session_cwds(void *db);
extern char *slermes_state_list_cron_job_runs(void *db, const char *job_id);
extern char *slermes_state_list_skill_scaffolded_sessions(void *db, int limit);
extern char *slermes_state_get_first_assistant_text(void *db, const char *session_id);
extern char *slermes_state_export_session_lineage(void *db, const char *session_id);
extern char *slermes_state_export_all(void *db, const char *source);

/* PoP: hs_portability_distinct_session_cwds @ slermes_state_portability.py:distinct_session_cwds */
char *hs_portability_distinct_session_cwds(void *db) {
    return slermes_state_distinct_session_cwds(db);
}

/* PoP: hs_portability_list_cron_job_runs @ slermes_state_portability.py:list_cron_job_runs */
char *hs_portability_list_cron_job_runs(void *db, const char *job_id) {
    return slermes_state_list_cron_job_runs(db, job_id);
}

/* PoP: hs_portability_list_skill_scaffolded_sessions @ slermes_state_portability.py:list_skill_scaffolded_sessions */
char *hs_portability_list_skill_scaffolded_sessions(void *db, int limit) {
    return slermes_state_list_skill_scaffolded_sessions(db, limit);
}

/* PoP: hs_portability_get_first_assistant_text @ slermes_state_portability.py:get_first_assistant_text */
char *hs_portability_get_first_assistant_text(void *db, const char *session_id) {
    return slermes_state_get_first_assistant_text(db, session_id);
}

/* PoP: hs_portability_export_session_lineage @ persistence/sqlite/housekeeping/_portability.py:export_session_lineage */
char *hs_portability_export_session_lineage(void *db, const char *session_id) {
    return slermes_state_export_session_lineage(db, session_id);
}

/* PoP: hs_portability_export_all @ persistence/sqlite/housekeeping/_portability.py:export_all */
char *hs_portability_export_all(void *db, const char *source) {
    return slermes_state_export_all(db, source);
}
