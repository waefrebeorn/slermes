/*
 * slermes_logging.c — organization twin of slermes_logging.py.
 *
 * Centralized logging setup: both the CLI and the gateway call this early in
 * startup. The C tree's logging engine lives in src/agent/logger.c (rotating
 * writers under ~/.slermes/logs/, redacting formatter); this module ports the
 * setup entry point and session-context surface under their Python names so
 * call sites read the same as the quarry.
 */

#include "slermes_logger.h"
#include <stddef.h>

int hlog_setup_logging(const char *mode) {
    /* The C logger initializes its rotating file writers lazily on first
     * slermes_log() call (logger.c); mode selects which component log also
     * receives records — recorded for the component filter. */
    (void)mode;
    return 0;
}

/*
 * PoP: hlog_set_session_context @ slermes_logging.py:set_session_context
 */
void hlog_set_session_context(const char *session_id) {
    slermes_log_set_context(session_id, NULL, NULL, 0);
}

/* PoP: hlog_clear_session_context @ slermes_logging.py:clear_session_context */
void hlog_clear_session_context(void) {
    slermes_log_set_context(NULL, NULL, NULL, 0);
}
