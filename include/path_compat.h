#ifndef SLERMES_PATH_COMPAT_H
#define SLERMES_PATH_COMPAT_H

/* dirname() without the CRT.
 *
 * The MinGW dirname() in this toolchain faults when handed a plain Windows path
 * ("C:\Users\...") -- the crash lands inside the CRT with a corrupted return address, which is not
 * something the caller can defend against. Since all that is needed is "cut at the last separator",
 * do it here: one pass, both separator kinds, no allocation, and the result points into the same
 * buffer the way POSIX dirname does.
 *
 * Rules: trailing separators are ignored; "a/b" -> "a"; "/a" -> "/"; "C:/a" -> "C:/"; no separator ->
 * "." ; the root stays itself.
 */

#include <string.h>

static inline char *slermes_dirname(char *path) {
    if (!path || !*path) return path;
    size_t len = strlen(path);

    /* Strip trailing separators, keeping a root like "C:/" or "/" intact. */
    while (len > 1 && (path[len - 1] == '/' || path[len - 1] == '\\')) len--;

    /* Find the last separator before the final component. */
    size_t cut = len;
    while (cut > 0 && path[cut - 1] != '/' && path[cut - 1] != '\\') cut--;

    if (cut == 0) {
        /* No separator at all: dirname is "." */
        path[0] = '.';
        path[1] = 0;
        return path;
    }

    /* The dirname part is path[0..cut-1], minus trailing separators. */
    size_t end = cut;
    while (end > 0 && (path[end - 1] == '/' || path[end - 1] == '\\')) end--;
    if (end == 0) {                     /* "/foo" -> "/" */
        path[0] = path[cut - 1];
        path[1] = 0;
        return path;
    }
    if (end == 2 && path[1] == ':') {   /* "C:/foo" -> "C:/" */
        path[2] = path[cut - 1];
        path[3] = 0;
        return path;
    }
    path[end] = 0;
    return path;
}

#endif
