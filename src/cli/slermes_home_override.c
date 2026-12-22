/* slermes_home_override.c — context-local Slermes home override.
 * LIVE twin: slermes_constants.set/reset/get_slermes_home_override.
 *
 * set_slermes_home_override expands the path BEFORE storing it:
 *
 *     path = _expand_slermes_home(str(path)) if path else path        slermes_constants.py:41
 *     def _expand_slermes_home(path: str) -> Path:                    slermes_constants.py:66
 *         return Path(os.path.expanduser(os.path.expandvars(path)))
 *
 * so a caller passing "~/profiles/work" or "$SLERMES_ROOT/x" stores the EXPANDED form, and every later
 * get_slermes_home_override() answers the expanded form. Storing the raw string is a silent divergence: get()
 * round-trips whatever went in, so a case that only checks the round-trip cannot see it.
 *
 * Three steps, in the reference's order, because each feeds the next:
 *   1. expandvars  — $NAME and ${NAME}; an UNDEFINED variable is left verbatim (both posixpath and ntpath leave it,
 *                    which is the opposite of shell behaviour and worth stating).
 *   2. expanduser  — a leading "~" alone becomes the user's home; "~user" is left alone (ntpath needs HOMEDRIVE/
 *                    HOMEPATH for that form and no caller in the reference passes one).
 *   3. Path(...)   — platform flavour: on Windows separators become backslashes and "." components are dropped;
 *                    no trailing separator in the string form. ".." is NOT resolved (that is .resolve()).
 */
#include <stdlib.h>
#include <string.h>

static __thread char *t_override;
static __thread unsigned t_token;

static int hc_is_sep(char c) { return c == '/' || c == '\\'; }

/* 1. $NAME / ${NAME}; an undefined name is copied unchanged. */
static void hc_expandvars(const char *in, char *out, size_t cap)
{
    size_t o = 0;
    for (size_t i = 0; in[i] && o + 1 < cap; i++) {
        if (in[i] != '$') { out[o++] = in[i]; continue; }
        size_t j = i + 1;
        int braced = 0;
        if (in[j] == '{') { braced = 1; j++; }
        if (!(in[j] == '_' || (in[j] >= 'A' && in[j] <= 'Z') || (in[j] >= 'a' && in[j] <= 'z'))) {
            out[o++] = '$';                        /* a lone '$' is data */
            continue;
        }
        size_t start = j;
        while (in[j] == '_' || (in[j] >= '0' && in[j] <= '9') || (in[j] >= 'A' && in[j] <= 'Z')
               || (in[j] >= 'a' && in[j] <= 'z')) j++;
        size_t end = j;
        if (braced) {
            if (in[j] != '}') { out[o++] = '$'; continue; }   /* unterminated: data */
            j++;
        }
        char name[256];
        size_t n = end - start;
        if (n == 0 || n >= sizeof name) { out[o++] = '$'; continue; }
        memcpy(name, in + start, n);
        name[n] = '\0';
        const char *val = getenv(name);
        if (!val) {
            size_t span = j - i;
            if (o + span + 1 >= cap) break;
            memcpy(out + o, in + i, span);
            o += span;
        } else {
            size_t vl = strlen(val);
            if (o + vl + 1 >= cap) break;
            memcpy(out + o, val, vl);
            o += vl;
        }
        i = j - 1;
    }
    out[o] = '\0';
}

/* 2. leading "~" or "~/", and ntpath's "~user": userhome = dirname(USERPROFILE), so "~someone/x" becomes
 *    C:\Users\someone\x on Windows. posixpath's "~user" needs the passwd database, which a C port cannot read
 *    portably (and no caller in the reference passes one), so on POSIX that form is copied through unchanged. */
static void hc_expanduser(const char *in, char *out, size_t cap)
{
    static __thread char parent[1024];
    const char *home = NULL;
    const char *restp = in + 1;

    if (in[0] == '~') {
        const char *base = NULL;
        size_t ulen = 0;
        if (in[1] == '\0' || hc_is_sep(in[1])) {
#ifdef _WIN32
            base = getenv("USERPROFILE");
            if (!base) {
                const char *dr = getenv("HOMEDRIVE"), *hp = getenv("HOMEPATH");
                if (dr && hp) { snprintf(parent, sizeof parent, "%s%s", dr, hp); base = parent; }
            }
#else
            base = getenv("HOME");
#endif
            if (base) { home = base; restp = in + 1; }
        } else {
#ifdef _WIN32
            size_t k = 1;
            while (in[k] && !hc_is_sep(in[k])) k++;
            ulen = k - 1;                                   /* characters of "user" */
            base = getenv("USERPROFILE");
            char homebuf[1024];
            if (!base) {
                const char *dr = getenv("HOMEDRIVE"), *hp = getenv("HOMEPATH");
                if (dr && hp && strlen(dr) + strlen(hp) < sizeof homebuf) {
                    snprintf(homebuf, sizeof homebuf, "%s%s", dr, hp);
                    base = homebuf;
                }
            }
            if (base && strlen(base) < sizeof homebuf) {
                size_t bl = strlen(base), cut = bl;
                memcpy(homebuf, base, bl + 1);
                while (cut > 0 && !hc_is_sep(homebuf[cut - 1])) cut--;   /* drop the last component */
                if (cut > 0) cut--;                                      /* and the separator before it */
                if (cut + 1 + ulen + 1 < sizeof parent) {
                    memcpy(parent, homebuf, cut);
                    parent[cut] = '\\';
                    memcpy(parent + cut + 1, in + 1, ulen);
                    parent[cut + 1 + ulen] = '\0';
                    home = parent;
                    restp = in + 1 + ulen;
                }
            }
#endif
        }
    }
    if (!home) {
        size_t n = strlen(in);
        if (n >= cap) n = cap - 1;
        memcpy(out, in, n);
        out[n] = '\0';
        return;
    }
    size_t hl = strlen(home);
    size_t rest = strlen(restp);
    if (hl + rest + 1 > cap) rest = cap - hl - 1;
    memcpy(out, home, hl);
    memcpy(out + hl, restp, rest);
    out[hl + rest] = '\0';
}

/* 3. Path(...) string form: platform separator, "." components dropped, no trailing separator. */
static void hc_normpath(const char *in, char *out, size_t cap)
{
#ifdef _WIN32
    const char sep = '\\';
#else
    const char sep = '/';
#endif
    size_t o = 0;
    size_t i = 0;
    while (in[i] && o + 1 < cap) {
        if (hc_is_sep(in[i])) {
            int at_root = (o == 0 && in[0] == '/');
            while (hc_is_sep(in[i])) i++;
            if (o > 0 || at_root) out[o++] = sep;   /* a leading separator stays: root-relative */
            continue;
        }
        if (in[i] == '.' && (in[i + 1] == '\0' || hc_is_sep(in[i + 1])) && (o == 0 || out[o - 1] == sep)) {
            i++;                                    /* a "." component is dropped ... */
            while (hc_is_sep(in[i])) i++;           /* ... along with the separators that framed it */
            continue;
        }
        out[o++] = in[i++];
    }
    while (o > 0 && out[o - 1] == sep) o--;         /* no trailing separator in str(Path) */
    out[o] = '\0';
}

/* Returns a nonzero reset token when an override is installed. */
unsigned hc_set_slermes_home_override(const char *home)
{
    free(t_override);
    t_override = NULL;
    if (!home || !*home) return 0;
    size_t cap = strlen(home) * 4 + 512;
    char *buf = malloc(cap);
    char *tmp = malloc(cap);
    if (!buf || !tmp) { free(buf); free(tmp); return 0; }
    hc_expandvars(home, buf, cap);
    hc_expanduser(buf, tmp, cap);
    hc_normpath(tmp, buf, cap);
    free(tmp);
    t_override = strdup(*buf ? buf : home);
    free(buf);
    return ++t_token;
}

void hc_reset_slermes_home_override(unsigned token)
{
    if (token && token == t_token) {
        free(t_override);
        t_override = NULL;
    }
}

/* PoP: get_slermes_home_override @ slermes_constants.py:get_slermes_home_override */
const char *hc_get_slermes_home_override(void)
{
    return (t_override && *t_override) ? t_override : NULL;
}
