/* gate: loops_parse_loop_args — C copy of
 * src/hermes_cli/loops_pure.c::loops_parse_loop_args (LIVE twin:
 * hermes_cli/loops.py::parse_loop_args).
 *
 * Emits the same compact JSON as Python's dict:
 *   {"interval_seconds":<int|null>,"prompt":<str>,"times":<int>,"until":<str>,
 *    "error":<str|null>,"forever":<bool>,"later":<bool>}
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include "watercup.h"

static int unit_seconds(const char *unit, long *out) {
    static const struct { const char *w; long s; } map[] = {
        { "d", 86400 }, { "day", 86400 }, { "days", 86400 },
        { "h", 3600 }, { "hr", 3600 }, { "hrs", 3600 }, { "hour", 3600 }, { "hours", 3600 },
        { "m", 60 }, { "min", 60 }, { "mins", 60 }, { "minute", 60 }, { "minutes", 60 },
        { "s", 1 }, { "sec", 1 }, { "secs", 1 }, { "second", 1 }, { "seconds", 1 },
        { "w", 604800 }, { "week", 604800 }, { "weeks", 604800 },
        NULL, 0
    };
    char buf[64];
    size_t n = strlen(unit);
    if (n >= sizeof buf) return 0;
    for (size_t i = 0; i < n; i++) buf[i] = (char)tolower((unsigned char)unit[i]);
    buf[n] = '\0';
    for (int i = 0; map[i].w; i++) if (strcmp(buf, map[i].w) == 0) { *out = map[i].s; return 1; }
    return 0;
}

/* Faithful port of LIVE parse_interval_token: strict h/m/s regex first, then
 * the heartbeat spelling set ("1.5h", "90 minutes", "2 hours"). */
static long wc_parse_interval_token(const char *token, int *ok) {
    *ok = 0;
    if (!token || !*token) return 0;
    long h = 0, mn = 0, sc = 0;
    int has_h = 0, has_m = 0, has_s = 0;
    const char *p = token;
    if (!isdigit((unsigned char)*p)) goto loose;
    if (isdigit((unsigned char)*p)) {
        long v = 0;
        const char *q = p;
        while (isdigit((unsigned char)*q)) { v = v * 10 + (*q - '0'); q++; }
        if (*q == 'h' || *q == 'H') { h = v; has_h = 1; p = q + 1; }
        else {
            long v2 = 0;
            const char *r = p;
            while (isdigit((unsigned char)*r)) { v2 = v2 * 10 + (*r - '0'); r++; }
            if (*r == 'm' || *r == 'M') { mn = v2; has_m = 1; p = r + 1; }
            else if (*r == 's' || *r == 'S') { sc = v2; has_s = 1; p = r + 1; }
            else goto loose;
        }
    }
    if (!has_m && isdigit((unsigned char)*p)) {
        long v = 0;
        const char *q = p;
        while (isdigit((unsigned char)*q)) { v = v * 10 + (*q - '0'); q++; }
        if (*q == 'm' || *q == 'M') { mn = v; has_m = 1; p = q + 1; }
    }
    if (!has_s && isdigit((unsigned char)*p)) {
        long v = 0;
        const char *q = p;
        while (isdigit((unsigned char)*q)) { v = v * 10 + (*q - '0'); q++; }
        if (*q == 's' || *q == 'S') { sc = v; has_s = 1; p = q + 1; }
    }
    if (*p != '\0') goto loose;
    if (!has_h && !has_m && !has_s) goto loose;
    {
        long total = h * 3600 + mn * 60 + sc;
        if (total <= 0) goto loose;
        *ok = 1;
        return total;
    }
loose:
    {
        double total = 0;
        int any = 0;
        const char *q = token;
        while (*q) {
            while (*q == ' ') q++;
            char *end = NULL;
            double num = strtod(q, &end);
            if (end == q) break;
            q = end;
            while (*q == ' ') q++;
            char unit[64];
            size_t ul = 0;
            if (isalpha((unsigned char)*q)) {
                while (isalpha((unsigned char)*q) && ul < sizeof unit - 1) unit[ul++] = *q++;
                unit[ul] = '\0';
            } else if (*q == '\0') {
                unit[0] = '\0';
            } else {
                break;
            }
            long s = 0;
            if (!unit_seconds(unit, &s)) break;
            total += num * (double)s;
            any = 1;
        }
        if (!any) return 0;
        *ok = 1;
        return total > 0 ? (long)total : 0;
    }
}

static void json_escape(const char *in, char *out, size_t outsz) {
    size_t o = 0;
    for (const char *q = in; *q && o + 2 < outsz; q++) {
        unsigned char c = (unsigned char)*q;
        if (c == '"' || c == '\\') { out[o++] = '\\'; out[o++] = (char)c; }
        else if (c == '\n') { out[o++] = '\\'; out[o++] = 'n'; }
        else if (c == '\r') { out[o++] = '\\'; out[o++] = 'r'; }
        else if (c == '\t') { out[o++] = '\\'; out[o++] = 't'; }
        else out[o++] = (char)c;
    }
    out[o] = '\0';
}

/* Replace the standalone flag token (at start or after whitespace, followed by
 * whitespace/end) with a single space, mirroring Python's re.sub(..., " ").
 * Returns 1 when something was stripped. */
static int wc_strip_flag(char *s, const char *flag) {
    size_t fl = strlen(flag);
    char *out = (char *)malloc(strlen(s) + 2);
    if (!out) return 0;
    size_t o = 0;
    int found = 0;
    for (size_t i = 0; s[i]; ) {
        if (strncmp(s + i, flag, fl) == 0 &&
            (i == 0 || isspace((unsigned char)s[i - 1])) &&
            (s[i + fl] == '\0' || isspace((unsigned char)s[i + fl]))) {
            out[o++] = ' ';
            found = 1;
            i += fl;
            if (s[i] == ' ' || s[i] == '\t' || s[i] == '\n' || s[i] == '\r') i++;  /* one adjacent ws */
            continue;
        }
        out[o++] = s[i++];
    }
    out[o] = '\0';
        strcpy(s, out);
        free(out);
        { char *l = s; while (*l == ' ') l++; if (l != s) memmove(s, l, strlen(l) + 1); }
        return found;
}

static char *loops_parse_loop_args(const char *text, char *out, size_t outsz) {
    WCUP_BEGIN("loops_parse_loop_args");
    char raw[8192];
        snprintf(raw, sizeof raw, "%s", text ? text : "");
        /* The harness convention: the literal text "NULL" is the null pointer. */
        if (strcmp(raw, "NULL") == 0) raw[0] = '\0';

    /* strip surrounding whitespace */
    char *lead = raw;
    while (*lead && isspace((unsigned char)*lead)) lead++;
    if (lead != raw) memmove(raw, lead, strlen(lead) + 1);
    size_t rl = strlen(raw);
    while (rl > 0 && isspace((unsigned char)raw[rl - 1])) raw[--rl] = '\0';

    long times = 0;
    char until[2048]; until[0] = '\0';
    long interval = -1;
    int forever = 0, later = 0;
    int err = 0;
    char errbuf[512] = "";

    /* standalone --forever / --later (may sit at position 0) */
        if (wc_strip_flag(raw, "--forever")) forever = 1;
        if (wc_strip_flag(raw, "--later")) later = 1;
    rl = strlen(raw);
    while (rl > 0 && isspace((unsigned char)raw[rl - 1])) raw[--rl] = '\0';

    /* B1: empty */
        if (raw[0] == '\0') {
            
            snprintf(errbuf, sizeof errbuf, "empty");
            err = 1;
            goto done_nofree;
        }
    

    /* B2/B3: --times N (needs a preceding whitespace) */
        {
            char *flag = strstr(raw, " --times");
            if (flag) {
                
                char *val = flag + 9;
                while (*val == ' ') val++;
                char tv[128];
                size_t i = 0;
                while (val[i] && !isspace((unsigned char)val[i]) && i < sizeof tv - 1) { tv[i] = val[i]; i++; }
                tv[i] = '\0';
                char *end = NULL;
                long tvv = strtol(tv, &end, 10);
                if (*end != '\0' || tvv < 1) {
                    snprintf(errbuf, sizeof errbuf,
                        "--times expects a positive integer, got '%s'", tv);
                    err = 1;
                    goto done_nofree;
                }
                times = tvv;
                memmove(flag, val + i, strlen(val + i) + 1);
                rl = strlen(raw);
                while (rl > 0 && isspace((unsigned char)raw[rl - 1])) raw[--rl] = '\0';
                { char *l2 = raw; while (*l2 == ' ') l2++; if (l2 != raw) memmove(raw, l2, strlen(l2) + 1); }
            }
        }

        /* B4: --until <rest> (needs a preceding whitespace) */
        {
            char *flag = strstr(raw, " --until");
            if (flag) {
                
                char *val = flag + 9;
                while (*val == ' ') val++;
                size_t len = strlen(val);
                while (len > 0 && isspace((unsigned char)val[len - 1])) val[--len] = '\0';
                if (len >= sizeof until) len = sizeof until - 1;
                memcpy(until, val, len);
                until[len] = '\0';
                memmove(flag, val + len, strlen(val + len) + 1);
                rl = strlen(raw);
                while (rl > 0 && isspace((unsigned char)raw[rl - 1])) raw[--rl] = '\0';
                { char *l2 = raw; while (*l2 == ' ') l2++; if (l2 != raw) memmove(raw, l2, strlen(l2) + 1); }
            }
        }

    /* B5: leading "every" sugar */
    {
        size_t sp = 0;
        while (raw[sp] && !isspace((unsigned char)raw[sp])) sp++;
        int is_every = (sp == 5 && strncasecmp(raw, "every", 5) == 0 &&
                        raw[5] && isspace((unsigned char)raw[sp]));
        if (is_every) {
            
            char *rest = raw + sp;
            while (*rest && isspace((unsigned char)*rest)) rest++;
            memmove(raw, rest, strlen(rest) + 1);
        } else {
            
        }
    }

    /* B6: leading interval token */
    char prompt[4096];
    prompt[0] = '\0';
    {
        size_t sp = 0;
        while (raw[sp] && !isspace((unsigned char)raw[sp])) sp++;
        char first[256];
        size_t fl = sp < sizeof first ? sp : sizeof first - 1;
        memcpy(first, raw, fl); first[fl] = '\0';
        int ok = 0;
        long v = wc_parse_interval_token(first, &ok);
        if (ok && v > 0) {
            
            interval = v;
            char *rest = raw + sp;
            while (*rest && isspace((unsigned char)*rest)) rest++;
            snprintf(prompt, sizeof prompt, "%s", rest);
        } else {
            
            snprintf(prompt, sizeof prompt, "%s", raw);
        }
    }

    /* B7: missing prompt */
    if (prompt[0] == '\0') {
        
        snprintf(errbuf, sizeof errbuf, "missing prompt (usage: /loop [interval] <prompt>)");
        err = 1;
    }
    

done_nofree:
    {
        char pe[8192], ue[2048], iv[64];
        json_escape(prompt, pe, sizeof pe);
        json_escape(until, ue, sizeof ue);
        if (interval < 0) strcpy(iv, "null");
        else snprintf(iv, sizeof iv, "%ld", interval);
        if (err)
                    snprintf(out, outsz,
                        "{\"interval_seconds\":null,\"prompt\":\"\",\"times\":0,\"until\":\"\","
                        "\"error\":\"%s\",\"forever\":%s,\"later\":%s}",
                        errbuf, forever ? "true" : "false", later ? "true" : "false");
        else
            snprintf(out, outsz,
                "{\"interval_seconds\":%s,\"prompt\":\"%s\",\"times\":%ld,"
                "\"until\":\"%s\",\"error\":null,\"forever\":%s,\"later\":%s}",
                iv, pe, times, ue, forever ? "true" : "false", later ? "true" : "false");
        char cup[64];
        WCUP_VALSTR(out);
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("loops_parse_loop_args");
    }
    return out;
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s loops_parse_loop_args <text>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        char out[16384];
        loops_parse_loop_args(argv[i], out, sizeof out);
    }
    return 0;
}