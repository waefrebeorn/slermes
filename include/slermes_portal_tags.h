#ifndef SLERMES_PORTAL_TAGS_H
#define SLERMES_PORTAL_TAGS_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Return the client=... tag for Nous Portal requests.
 *
 * Format: "client=slermes-client-v<MAJOR>.<MINOR>.<PATCH>".
 *
 * @return Newly allocated string. Caller must free().
 */
char *slermes_client_tag(void);

/**
 * Return the canonical list of Nous Portal product tags as a JSON array string.
 *
 * Always returns a fresh JSON string so callers can use it directly
 * in extra_body / tags fields.
 *
 * @return Newly allocated JSON array string. Caller must free().
 */
char *slermes_nous_portal_tags_json(void);

/**
 * Return the Slermes version string (e.g. "0.15.1-slermes").
 * Port of Python: _slermes_version()
 *
 * @return Pointer to static version string (NOT caller-owned).
 */
const char *slermes_version(void);

/** Set / get / reset the ambient conversation id (Python ContextVar equivalent).
 *  Used by provider profiles for sticky session_id plumbing. */
void slermes_set_conversation_context(const char *id);
void slermes_reset_conversation_context(void);
const char *slermes_get_conversation_context_id(void);

/** Build a Nous Portal conversation tag from a session id.
 *  @return Newly allocated string "conversation=<session_id>". Caller must free(). */
char *slermes_conversation_tag(const char *session_id);

#ifdef __cplusplus
}
#endif

#endif /* SLERMES_PORTAL_TAGS_H */
