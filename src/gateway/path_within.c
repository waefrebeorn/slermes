/* _path_is_within -- lexical containment test, ported from gateway/platforms/base.py.
 *
 * Python:  def _path_is_within(path: Path, root: Path) -> bool
 *              with contextlib.suppress(ValueError):
 *                  path.relative_to(root)
 *                  return True
 *              return False
 *
 * The behaviour that matters is PurePath.relative_to, which is PURELY LEXICAL -- it does not touch the
 * filesystem, does not resolve symlinks and does not collapse "..". Measured against live Python on this
 * Windows host, the rules are:
 *   - components, not characters: "/a/bc".relative_to("/a") succeeds (it yields "bc"), because the second
 *     component is "bc", a different component -- not a string prefix that must be followed by a separator;
 *   - BOTH '/' and '\\' separate, since Path is WindowsPath here, so "\\a\\b" and "/a/b" tokenise alike;
 *   - "." components are dropped; ".." is KEPT as an ordinary component, so "/a/../b" IS within "/a";
 *   - empty components from "//" are dropped;
 *   - case-insensitive comparison ("/a/b" is within "/A") -- Windows semantic, measured, not assumed;
 *   - an absolute path is never within a relative root and vice versa;
 *   - a drive letter ("C:") is a root component, so "C:/x/y" is within "C:/x" but not within "D:/x";
 *   - path == root succeeds ("relative_to" yields "."), and an empty path is "." which is NOT within "/a".
 *
 * Security note: because ".." is never collapsed, "/safe/../etc/passwd" tests as WITHIN "/safe". That is what
 * Python does, so the port matches it deliberately -- a caller that needs real containment must resolve first.
 */
#include <ctype.h>
#include <string.h>
#include <stdbool.h>
#include <stdio.h>

#define WP_MAX_COMP 128
#define WP_MAX_LEN 1024

typedef struct {
    char comp[WP_MAX_COMP][WP_MAX_LEN];
    int n;
    bool abs;
    bool drive;
} wp_path_t;

static void wp_lower(char *s) {
    for (; *s; ++s) *s = (char)tolower((unsigned char)*s);
}

/* Split into components following PurePath rules. Returns false if the path is too long to represent. */
/* Split into PureWindowsPath components. Measured parts, from live Python on this host:
 *   '\\a\\b'      -> ('\\\\a\\', 'b')      abs  (UNC: host+share fused into the root component)
 *   '\\host\\share\\x' -> ('\\\\host\\share\\', 'x')
 *   'C:'          -> ('C:',)        NOT absolute (drive-relative)
 *   'C:/'         -> ('C:\\',)      absolute
 *   'C:foo'       -> ('C:', 'foo')  NOT absolute
 *   '/'           -> ('\\',)        NOT absolute (root of the current drive)
 *   '.'           -> ()             NOT absolute
 *   'a//b'        -> ('a','b')
 * so "absolute" is NOT the same as "starts with a separator" on Windows -- that distinction is the one that
 * made \a\b vs \a and C: vs C:/ disagree on the first attempt.
 */
static bool wp_split(const char *s, wp_path_t *w) {
    w->n = 0; w->abs = false; w->drive = false;
    if (!s) s = "";
    const char *p = s;
    char *dst;

    bool sep0 = (*p == '/' || *p == '\\');
    bool sep1 = sep0 && (p[1] == '/' || p[1] == '\\');

    if (isalpha((unsigned char)p[0]) && p[1] == ':') {
        dst = w->comp[w->n];
        *dst++ = p[0];                 /* drive keeps its case: Python's parts are ('C:\\', ...) */
        *dst++ = ':';
        p += 2;
        if (*p == '/' || *p == '\\') {
            *dst++ = '\\'; *dst = 0;   /* ONE backslash: parts[0] == 'C:\\' */
            w->abs = true;
            while (*p == '/' || *p == '\\') p++;
        } else {
            *dst = 0;
        }
        w->n++; w->drive = true;
    } else if (sep1) {
        const char *q = p;
        while (*q == '/' || *q == '\\') q++;
        const char *host = q;
        while (*q && *q != '/' && *q != '\\') q++;
        size_t hl = (size_t)(q - host);
        if (*q == '/' || *q == '\\') q++;                 /* exactly ONE separator: share may be empty */
        const char *share = q;
        while (*q && *q != '/' && *q != '\\') q++;
        size_t sl = (size_t)(q - share);
        dst = w->comp[w->n];
        *dst++ = '\\'; *dst++ = '\\';
        if (hl >= 200 || sl >= 200) return false;
        memcpy(dst, host, hl); dst += hl;
        *dst++ = '\\';
        memcpy(dst, share, sl); dst += sl;
        *dst++ = '\\'; *dst = 0;   /* \\host\share\ */
        w->n++; w->abs = true; w->drive = true;
        p = q;
    } else if (sep0) {
        dst = w->comp[w->n];
        *dst++ = '\\'; *dst = 0;   /* bare root: ONE backslash, and NOT absolute */
        w->n++; w->drive = true;
        while (*p == '/' || *p == '\\') p++;
    }

    while (*p) {
        const char *start = p;
        while (*p && *p != '/' && *p != '\\') p++;
        size_t clen = (size_t)(p - start);
        while (*p == '/' || *p == '\\') p++;
        if (clen == 0) continue;
        if (clen == 1 && start[0] == '.') continue;
        if (clen >= WP_MAX_LEN || w->n >= WP_MAX_COMP) return false;
        memcpy(w->comp[w->n], start, clen);
        w->comp[w->n][clen] = 0;
        w->n++;
    }
    return true;
}

/* Windows compares components case-insensitively without rewriting them (parts keep their case). */
static int wp_cmp(const char *a, const char *b) {
    for (;; ++a, ++b) {
        unsigned char ca = (unsigned char)tolower((unsigned char)*a);
        unsigned char cb = (unsigned char)tolower((unsigned char)*b);
        if (ca != cb) return (int)ca - (int)cb;
        if (!ca) return 0;
    }
}

bool path_is_within(const char *path, const char *root) {
    wp_path_t p, r;
    if (!wp_split(path, &p) || !wp_split(root, &r)) return false;
    if (p.abs != r.abs) return false;
    if (p.drive != r.drive) return false;
    if (p.n < r.n) return false;
    for (int i = 0; i < r.n; i++) {
        if (wp_cmp(p.comp[i], r.comp[i]) != 0) return false;
    }
    return true;
}

int wp_dump_parts(const char *s, char *out, int cap) {
    wp_path_t w; out[0]=0; if(!wp_split(s,&w)) return 0;
    int used=0;
    for(int i=0;i<w.n;i++) used+=snprintf(out+used,(size_t)(cap-used),"%s%s",i?"|":"",w.comp[i]);
    return w.abs?1:0;
}

int wp_dump_hex(const char *s, char *out, int cap) {
    wp_path_t w; int used=0; out[0]=0;
    if(!wp_split(s,&w)) return -1;
    for(int i=0;i<w.n;i++){
        if(i) used+=snprintf(out+used,(size_t)(cap-used),"/");
        for(const unsigned char *q=(const unsigned char*)w.comp[i];*q;q++)
            used+=snprintf(out+used,(size_t)(cap-used),"%02x",*q);
    }
    return 0;
}
