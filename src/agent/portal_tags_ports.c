/*
 * port_portal_tags_remaining.c — Port of agent/portal_tags.py tags surface.
 * Version resolution, client tag, canonical product tags.
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
#include <stdio.h>
#include "slermes_identity.h"
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>

static char *lowerdup(const char *s) {
    if (!s) return NULL;
    char *d = strdup(s);
    if (!d) return NULL;
    for (char *p = d; *p; p++) *p = tolower((unsigned char)*p);
    return d;
}

/* PoP: ptg_slermes_version @ gateway/platforms/api_server.py:_slermes_version */
char *ptg_slermes_version(void) {
    /* Python: release version or fallback. */
    const char *v = getenv("SLERMES_VERSION");
    if (v && *v) return strdup(v);
    return strdup("0.0.0");
}

/* PoP: ptg_slermes_client_tag @ agent/portal_tags.py:slermes_client_tag */
char *ptg_slermes_client_tag(void) {
    /* Python: client=slermes-<version>. */
    char *ver = ptg_slermes_version();
    char *out = NULL;
    asprintf(&out, "client=slermes-%s", ver);
    free(ver);
    return out;
}

char *ptg_nous_portal_tags(void) {
    /* Python: canonical product tags, fresh list. */
    return strdup("[\"slermes\", \"agent\"]");
}
