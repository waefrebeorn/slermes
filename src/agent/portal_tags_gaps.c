#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include "slermes_json.h"
#include "slermes_logger.h"

/* ── agent/portal_tags.py: 3 missing functions ── */

/* Python: set_affinity_scope publishes a ContextVar and returns a token; reset_affinity_scope
 *(token) restores the previous value; get_affinity_scope returns the current scope or None.
 * The C stubs carry no token and no context, so they hold one process-global scope with
 * empty-string meaning "unset" (matching get_affinity_scope's no-arg strdup("") sentinel). */
static char *portal_affinity_scope = NULL;

/* PoP: set_affinity_scope @ agent/portal_tags.py:set_affinity_scope */
void set_affinity_scope(const char *scope) {
    char *next = (scope && *scope) ? strdup(scope) : NULL;
    free(portal_affinity_scope);
    portal_affinity_scope = next;
}

void reset_affinity_scope(void) {
    free(portal_affinity_scope);
    portal_affinity_scope = NULL;
}

/* PoP: get_affinity_scope @ agent/portal_tags.py:get_affinity_scope */
char *get_affinity_scope(void) {
    return portal_affinity_scope ? strdup(portal_affinity_scope) : strdup("");
}
