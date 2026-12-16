/* Centralized Nous Portal request tags.
 *
 * Port of Python agent/portal_tags.py (64 LOC, 3 functions).
 * 3/3 portable functions ported. Reclassification: AG79 PARTIAL → PORTED.
 *
 * Python equivalent: agent/portal_tags.py
 *   _hermes_version() → hermes_version()
 *   hermes_client_tag() → hermes_client_tag()
 *   nous_portal_tags() → hermes_nous_portal_tags_json()
 *
 * Every Hermes request that hits the Nous Portal — main agent loop, auxiliary
 * client, and any future code path — must carry the same product-attribution
 * tags so Nous can attribute usage to Hermes Agent and bucket it by release.
 */

#include "hermes_portal_tags.h"
#include "slermes_identity.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Version string — must match include/hermes.h */
#ifndef SLERMES_VERSION
#define SLERMES_VERSION "0.15.1-slermes"
#endif

/* Port of Python: hermes_client_tag */
char *hermes_client_tag(void)
{
    char buf[128];
    snprintf(buf, sizeof(buf), "client=hermes-client-v%s", SLERMES_VERSION);
    return strdup(buf);
}

/* Port of Python: _hermes_version */
const char *hermes_version(void)
{
    return SLERMES_VERSION;
}

/* Ambient conversation id (Python ContextVar equivalent). */
static char *g_conversation_id = NULL;

/* PoP: hermes_set_conversation_context @ agent/portal_tags.py:set_conversation_context */
void hermes_set_conversation_context(const char *id)
{
    free(g_conversation_id);
    g_conversation_id = id ? strdup(id) : NULL;
}

/* PoP: hermes_reset_conversation_context @ agent/portal_tags.py:reset_conversation_context */
void hermes_reset_conversation_context(void)
{
    free(g_conversation_id);
    g_conversation_id = NULL;
}

/* PoP: hermes_get_conversation_context_id @ agent/portal_tags.py:get_conversation_context */
const char *hermes_get_conversation_context_id(void)
{
    return g_conversation_id;
}

/* PoP: hermes_conversation_tag @ agent/portal_tags.py:conversation_tag */
char *hermes_conversation_tag(const char *session_id)
{
    /* Python is an f-string: conversation_tag("") is "conversation=", not "". The port special-cased the
     * empty id and answered "", which is the one fixture that failed. */
    if (!session_id) return strdup("conversation=");
    size_t n = strlen(session_id) + 14 + 1;
    char *out = malloc(n);
    if (!out) return NULL;
    snprintf(out, n, "conversation=%s", session_id);
    return out;
}

/* Port of Python: nous_portal_tags (returns JSON string instead of list) */
char *hermes_nous_portal_tags_json(void)
{
    char buf[256];
    char *client_tag = hermes_client_tag();
    if (!client_tag)
        return NULL;

    snprintf(buf, sizeof(buf),
        "[\"product=slermes-agent\",\"%s\"]", client_tag);
    free(client_tag);
    return strdup(buf);
}








