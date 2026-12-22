/*
 * port_slermes_cli_sizefmt.c — C11 port of slermes_cli/sizefmt.py
 *
 * Small shared byte-formatting helper. Accepts a numeric string (anything
 * float() would accept); returns "?" for NULL/unparseable input so display
 * call sites never raise.
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE

#include "port_slermes_cli_sizefmt.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* PoP: szf_format_bytes @ slermes_cli/sizefmt.py:format_bytes */
char *szf_format_bytes(const char *input) {
    if (!input) return strdup("?");
    /* Python float(): trims whitespace, accepts single underscores between
     * digits ("1_000"), inf/nan words. Normalize into a scratch copy. */
    char scratch[256];
    {
        const char *p = input;
        while (*p == ' ' || *p == '\t' || *p == '\n' || *p == 13 || *p == 11 || *p == 12) p++;
        size_t n = strlen(p);
        while (n > 0 && (p[n-1] == ' ' || p[n-1] == '\t' || p[n-1] == '\n' ||
                         p[n-1] == 13 || p[n-1] == 11 || p[n-1] == 12)) n--;
        if (n == 0 || n >= sizeof(scratch)) return strdup("?");
        memcpy(scratch, p, n);
        scratch[n] = '\0';
        /* underscore validation: single _ between digits only */
        for (size_t i = 0; scratch[i]; i++) {
            if (scratch[i] == '_') {
                if (i == 0 || scratch[i+1] == '\0' ||
                    !isdigit((unsigned char)scratch[i-1]) ||
                    !isdigit((unsigned char)scratch[i+1]))
                    return strdup("?");
            }
        }
        size_t w = 0;
        for (size_t i = 0; scratch[i]; i++)
            if (scratch[i] != '_') scratch[w++] = scratch[i];
        scratch[w] = '\0';
    }
    char *end = NULL;
    double size = strtod(scratch, &end);
    if (end == scratch || (end && *end != '\0')) {
        /* not a clean number -> "?" (mirrors float() raising) */
        return strdup("?");
    }
    if (size < 1024.0) {
        char buf[64];
        snprintf(buf, sizeof buf, "%d B", (int)size);
        return strdup(buf);
    }
    static const char *units[] = {"KB", "MB", "GB"};
    for (int i = 0; i < 3; i++) {
        size /= 1024.0;
        if (size < 1024.0) {
            char buf[64];
            snprintf(buf, sizeof buf, "%.1f %s", size, units[i]);
            return strdup(buf);
        }
    }
    char buf[64];
    snprintf(buf, sizeof buf, "%.1f TB", size / 1024.0);
    return strdup(buf);
}
