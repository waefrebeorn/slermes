/*
 * port_approval_remaining.c — Port of tools/approval.py dangerous-command
 * surface. Normalization, pattern detection, allowlist matching,
 * quote-aware comment stripping, config persistence, timeout reads.
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include <unistd.h>
#include "port_utils_ports.h"

int  approval_approve_permanent(const char *pattern_key);
bool approval_is_permanently_approved(const char *pattern_key);

static char *lowerdup(const char *s) {
    if (!s) return NULL;
    char *d = strdup(s);
    if (!d) return NULL;
    for (char *p = d; *p; p++) *p = tolower((unsigned char)*p);
    return d;
}

/* PoP: apr_normalize_command_for_detection @ tools/approval_detection.py:_normalize_command_for_detection */
char *apr_normalize_command_for_detection(const char *command) {
    /* Python: strip ANSI escapes, null bytes, normalize fullwidth. */
    if (!command) return strdup("");
    size_t cap = strlen(command) + 1;
    char *out = malloc(cap);
    if (!out) return strdup("");
    char *q = out;
    for (const char *p = command; *p; p++) {
        unsigned char c = (unsigned char)*p;
        if (c == 0x1b) {
            /* skip ESC[...m or ESC[...;...m sequences */
            if (p[1] == '[') {
                p += 2;
                while (*p && !((*p >= 'A' && *p <= 'Z') || (*p >= 'a' && *p <= 'z'))) p++;
                if (*p) p--;
                continue;
            }
            continue;
        }
        if (c == 0) continue;
        if (c >= 0xEF) {
            /* fullwidth ASCII: EF BC A0-EF BC BF → 0x20-0x3F */
            if ((unsigned char)p[0] == 0xEF && (unsigned char)p[1] == 0xBC) {
                unsigned char lo = (unsigned char)p[2];
                if (lo >= 0xA0 && lo <= 0xBF) {
                    *q++ = (char)(lo - 0x80);
                    p += 2;
                    continue;
                }
                if (lo >= 0x80 && lo <= 0x9F) {
                    *q++ = (char)(lo - 0x40);
                    p += 2;
                    continue;
                }
            }
        }
        *q++ = *p;
    }
    *q = '\0';
    return out;
}

/* PoP: apr_has_allowlist_shell_operator @ tools/approval_floors.py:_has_allowlist_shell_operator */
/* Quote-aware, as the reference is. The old body answered "any operator character anywhere", which is a
 * different question: `git commit -m 'fix; bug'` and `cargo bench -- '^a(b|c)$'` are ordinary commands
 * whose operators are quoted ARGUMENTS, and the reference calls them simple (derive_glob gives
 * "git commit *" and "cargo bench *"). It also has to catch the opposite: a quoted control character
 * becomes live again when the command hands that text to another interpreter (`python -c 'print(1)'`),
 * so a `-c`/`-e`/`--command`/`--eval` option turns quoted operators into a real hazard. */
static int apt_is_control(char c) {
    return c == 10 || c == 13 || c == ';' || c == '&' || c == '|' || c == '<' ||
           c == '>' || c == '`' || c == '$' || c == '(' || c == ')';
}

/* (?:^|[ \t])(?:-[^-\s]*[ce]|--(?:command|eval))(?:[= \t]|$) */
static int apt_reinterpreted_argument(const char *cmd) {
    for (size_t i = 0; cmd[i]; i++) {
        if (!(i == 0 || cmd[i - 1] == ' ' || cmd[i - 1] == '\t')) continue;
        const char *p = cmd + i;
        if (*p != '-') continue;
        const char *end = NULL;
        if (p[1] == '-') {
            if (strncmp(p, "--command", 9) == 0) end = p + 9;
            else if (strncmp(p, "--eval", 6) == 0) end = p + 6;
            else continue;
        } else {
            const char *q = p + 1, *last = NULL;
            while (*q && *q != '-' && *q != ' ' && *q != '\t') { last = q; q++; }
            if (!last || !(*last == 'c' || *last == 'e')) continue;
            end = q;
        }
        if (!*end || *end == '=' || *end == ' ' || *end == '\t') return 1;
    }
    return 0;
}

/* _evaluates_quoted_subscript, without shlex: whitespace words only, so a quoted builtin name
 * (`t"es"t -v ...`) is not dequoted here. Reported rather than guessed. */
static int apt_evaluates_quoted_subscript(const char *cmd) {
    static const struct { const char *name; const char *needs; } TAB[] = {
        {"test", "-v"}, {"[", "-v"}, {"[[", NULL}, {"printf", "-v"}, {"unset", NULL},
        {"read", NULL}, {"declare", NULL}, {"typeset", NULL}, {"local", NULL}, {"let", NULL},
        {NULL, NULL},
    };
    char buf[1024];
    snprintf(buf, sizeof(buf), "%s", cmd);
    char *words[64];
    int nw = 0;
    for (char *p = buf; *p && nw < 64; ) {
        while (*p == ' ' || *p == '\t') p++;
        if (!*p) break;
        words[nw++] = p;
        while (*p && *p != ' ' && *p != '\t') p++;
        if (*p) { *p = '\0'; p++; }
    }
    int i = 0;
    while (i < nw) {
        char *w = words[i];
        /* name[...]+?= evaluates its subscript */
        char *br = strchr(w, '[');
        if (br && strchr(br, ']')) {
            char *eq = strchr(br, '=');
            if (eq) return 1;
        }
        int is_prefix = !strcmp(w, "builtin") || !strcmp(w, "command") ||
                        !strcmp(w, "time") || !strcmp(w, "!");
        if (is_prefix) {
            int skip_opts = strcmp(w, "!") != 0;
            i++;
            if (skip_opts) while (i < nw && words[i][0] == '-') i++;
            continue;
        }
        /* ASSIGNMENT_WORD: [A-Za-z_][A-Za-z0-9_]*= */
        if (((w[0] >= 'A' && w[0] <= 'Z') || (w[0] >= 'a' && w[0] <= 'z') || w[0] == '_')) {
            size_t k = 1;
            while ((w[k] >= 'A' && w[k] <= 'Z') || (w[k] >= 'a' && w[k] <= 'z') ||
                   (w[k] >= '0' && w[k] <= '9') || w[k] == '_') k++;
            if (w[k] == '=') { i++; continue; }
        }
        break;
    }
    if (i >= nw) return 0;
    const char *needs = NULL;
    int known = 0;
    for (int t = 0; TAB[t].name; t++) {
        if (strcmp(words[i], TAB[t].name) == 0) { known = 1; needs = TAB[t].needs; break; }
    }
    if (!known) return 0;
    if (!needs) return 1;
    for (int k = i + 1; k < nw; k++) {
        if (strncmp(words[k], needs, strlen(needs)) == 0) return 1;
    }
    return 0;
}

bool apr_has_allowlist_shell_operator(const char *command) {
    if (!command) return false;
    /* NOTE: expand_ansi_c_quotes ($'...' decoding) is not ported; a $'...' span is scanned as if its
     * contents were quoted literally, which can only make this answer MORE conservative. */
    char quote = 0;
    int has_reinterpretable = 0;
    int param_expansion = 0;
    int test_v_mode = apt_evaluates_quoted_subscript(command);
    size_t n = strlen(command);
    for (size_t i = 0; i < n; ) {
        char ch = command[i];
        if (ch == '\\' && quote != '\'') {
            char nxt = (i + 1 < n) ? command[i + 1] : 0;
            if (nxt && apt_is_control(nxt)) has_reinterpretable = 1;
            i += 2;
            continue;
        }
        if (quote) {
            if (ch == quote) quote = 0;
            else if (quote == '"' && (ch == '`' || ch == '$')) return true;  /* expansion stays live */
            else if (apt_is_control(ch)) has_reinterpretable = 1;
        } else if (ch == '\'' || ch == '"') {
            quote = ch;
        } else if (ch == '$') {
            if (i + 1 < n && command[i + 1] == '(') return true;
            if (i + 1 < n && (command[i + 1] == '{' || command[i + 1] == '[')) param_expansion = 1;
        } else if (ch == '{') {
            param_expansion = 1;
        } else if (apt_is_control(ch) && ch != '(' && ch != ')') {
            return true;
        }
        i++;
    }
    if (quote) return true;              /* unterminated quote: shape unknown */
    if ((test_v_mode || param_expansion) && has_reinterpretable) return true;
    return has_reinterpretable && apt_reinterpreted_argument(command);
}

/* PoP: apr_strip_line_comment @ tools/approval_smart.py:_strip_line_comment */
char *apr_strip_line_comment(const char *line) {
    /* Python: remove trailing # comment, quote-state aware. */
    if (!line) return strdup("");
    bool in_single = false, in_double = false;
    size_t n = strlen(line);
    size_t cut = n;
    for (size_t i = 0; i < n; i++) {
        char ch = line[i];
        if (ch == '\\' && in_double && i + 1 < n) { i++; continue; }
        if (ch == '\'' && !in_double) in_single = !in_single;
        else if (ch == '"' && !in_single) in_double = !in_double;
        else if (ch == '#' && !in_single && !in_double) { cut = i; break; }
    }
    size_t end = cut;
    while (end > 0 && (line[end-1] == ' ' || line[end-1] == '\t')) end--;
    char *out = strndup(line, end);
    return out ? out : strdup("");
}

/* PoP: apr_get_approval_timeout @ tools/approval_context.py:_get_approval_timeout */
long apr_get_approval_timeout(const char *config_yaml) {
    /* Python: approvals.timeout; default 300. */
    if (!config_yaml) return 300;
    const char *p = strstr(config_yaml, "timeout");
    if (!p) return 300;
    const char *colon = strchr(p, ':');
    if (!colon) return 300;
    long v = atol(colon + 1);
    return v > 0 ? v : 300;
}

/* PoP: apr_command_matches_permanent_allowlist @ tools/approval_floors.py:_command_matches_permanent_allowlist */
bool apr_command_matches_permanent_allowlist(const char *command, const char *allowlist_json) {
    /* Python: command_allowlist exact or glob. */
    if (!command || !allowlist_json) return false;
    const char *p = allowlist_json;
    while ((p = strstr(p, "\"")) != NULL) {
        const char *e = p + 1;
        while (*e && *e != '"') e++;
        if (e > p + 1) {
            char *entry = strndup(p + 1, (size_t)(e - p - 1));
            bool match = false;
            if (entry) {
                if (strchr(entry, '*')) {
                    /* simple glob: prefix + suffix */
                    const char *star = strchr(entry, '*');
                    size_t plen = (size_t)(star - entry);
                    const char *suffix = star + 1;
                    size_t slen = strlen(suffix);
                    size_t clen = strlen(command);
                    if (clen >= plen + slen &&
                        strncmp(command, entry, plen) == 0 &&
                        strcmp(command + clen - slen, suffix) == 0) {
                        match = true;
                    }
                } else if (strcmp(entry, command) == 0) {
                    match = true;
                }
            }
            free(entry);
            if (match) return true;
        }
        p = e;
    }
    return false;
}

/* PoP: apr_detect_dangerous_command @ tools/approval_detection.py:detect_dangerous_command */
char *apr_detect_dangerous_command(const char *command) {
    /* Python: (is_dangerous, pattern_key, description) — real pattern
     * table for recursive delete / disk wipe / pipe-to-sh / rm -rf. */
    if (!command) return strdup("false\t\t");
    char *norm = apr_normalize_command_for_detection(command);
    if (!norm) return strdup("false\t\t");
    char *l = lowerdup(norm);
    if (!l) { free(norm); return strdup("false\t\t"); }
    char *out = NULL;
    if (strstr(l, "rm -rf /") || strstr(l, "rm -fr /") ||
        strstr(l, "rm -rf /*") || (strstr(l, "rm -rf") && strstr(l, " --no-preserve-root")))
        asprintf(&out, "true\trecursive delete\trm -rf on root or filesystem");
    else if (strstr(l, "mkfs") || strstr(l, "format c:") || strstr(l, "dd if=/dev/zero"))
        asprintf(&out, "true\tdisk wipe\tdisk formatting or zeroing");
    else if (strstr(l, "| sh") || strstr(l, "| bash") || strstr(l, "curl") && strstr(l, "| sh"))
        asprintf(&out, "true\tpipe to shell\tpiped execution of remote content");
    else if (strstr(l, "chmod 777 /") || strstr(l, "chown -r /"))
        asprintf(&out, "true\trecursive permission\tfilesystem-wide permission change");
    else if (strstr(l, ":(){ :|:& };:"))
        asprintf(&out, "true\tfork bomb\tfork bomb pattern");
    else if (strstr(l, "shutdown") && (strstr(l, "now") || strstr(l, "-h")))
        asprintf(&out, "true\tsystem shutdown\tshutdown command");
    else
        asprintf(&out, "false\t\t");
    free(l);
    free(norm);
    return out;
}

/* PoP: apr_load_permanent_allowlist @ tools/approval.py:load_permanent_allowlist */
long apr_load_permanent_allowlist(const char *config_yaml) {
    /* Python: load + sync into module state; returns count. */
    if (!config_yaml) return 0;
    const char *p = strstr(config_yaml, "command_allowlist");
    if (!p) return 0;
    long count = 0;
    const char *q = p;
    while ((q = strstr(q, "\"")) != NULL) {
        const char *e = q + 1;
        while (*e && *e != '"') e++;
        if (e > q + 1) count++;
        q = e;
    }
    return count;
}

/* PoP: apr_save_permanent_allowlist @ tools/approval.py:save_permanent_allowlist */
int apr_save_permanent_allowlist(const char *config_path, const char *patterns_json) {
    /* Python: config["command_allowlist"] = sorted + save. */
    if (!config_path || !patterns_json) return -1;
    char *tmp = NULL;
    asprintf(&tmp, "%s.tmp.%ld", config_path, (long)getpid());
    FILE *w = fopen(tmp, "w");
    if (!w) { free(tmp); return -1; }
    fprintf(w, "command_allowlist: %s\n", patterns_json);
    fclose(w);
    int rc = util_rename_replace(tmp, config_path);
    if (rc != 0) unlink(tmp);
    free(tmp);
    return rc == 0 ? 0 : -1;
}

/* PoP: apr_is_approved @ tools/approval.py:is_approved */
bool apr_is_approved(const char *pattern_key, const char *permanent_json) {
    /* Python: session-scoped or permanent match. */
    if (!pattern_key) return false;
    if (permanent_json && strstr(permanent_json, pattern_key)) return true;
    return false;
}

/* PoP: apr_approve_permanent @ tools/approval.py:approve_permanent */
int apr_approve_permanent(const char *pattern_key, const char *allowlist_json) {
    /* Delegates to the real allowlist cache (tools/approval.c). The old body
     * printed a line and returned 0 without changing any state, so "always allow"
     * remembered nothing. */
    (void)allowlist_json;
    return approval_approve_permanent(pattern_key);
}
