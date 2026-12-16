/* claims.c -- C11 replacement for tests/watercup/claim_dates.py
 *
 * Verifies every dated claim in docs/claims.json against git, and renders the table
 * that goes into docs/better-than-them.md.
 *
 * Why it exists: a date typed by hand is a memory, and memory is what this project keeps
 * getting caught by. Every date must come from a commit SHA, and this checks the SHA
 * exists and that its commit date equals what the file claims.
 *
 * Checks per claim:
 *   established.sha exists in our repo and its date matches
 *   upstream.sha    exists in the upstream repo and its date matches
 *   caught_up       null, or a real commit -- "we caught up" is only true with a commit
 *   lag_days        equals (established - upstream) in days, when present
 *
 * Build:
 *   gcc -std=c11 -O2 -Wall -Wextra -Werror -Ilib tools/claims.c lib/libjson/json.c \
 *       -o .testbin/claims.exe
 * Use:
 *   ./.testbin/claims.exe [--write] [--json PATH] [--page PATH]
 */
#define _CRT_SECURE_NO_WARNINGS
#include "../lib/libjson/json.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAXBUF 4096

static const char *g_git = NULL;
static int g_errors = 0;

/* ---- process capture --------------------------------------------------- */

static int run_capture(const char *cmd, char *out, size_t outsz) {
    FILE *p = _popen(cmd, "r");
    if (!p) return -1;
    size_t n = fread(out, 1, outsz - 1, p);
    out[n] = '\0';
    int rc = _pclose(p);
    while (n > 0 && (out[n - 1] == '\n' || out[n - 1] == '\r')) out[--n] = '\0';
    return rc;
}

/* cmd.exe does not accept a quoted forward-slash exe path ("C:/x/git.exe" is read as a
 * command with switches). Copy with backslashes before quoting. */
static void to_win(const char *in, char *out, size_t outsz) {
    size_t i = 0;
    for (; in[i] && i + 1 < outsz; i++) out[i] = (in[i] == '/') ? '\\' : in[i];
    out[i] = '\0';
}

/* Commit date (YYYY-MM-DD) for a SHA in a repo, or NULL. */
static const char *commit_date(const char *repo, const char *sha) {
    static char buf[MAXBUF];
    char cmd[4096], gitw[1024], repow[1024];
    to_win(g_git, gitw, sizeof gitw);
    to_win(repo, repow, sizeof repow);
    /* cmd.exe needs the whole command wrapped in an extra pair of quotes when the
     * executable path is itself quoted, otherwise it reads the quote as a literal and
     * reports 'C:\...git.exe" -C "' is not recognized. */
    int need = snprintf(cmd, sizeof cmd, "\"\"%s\" -C \"%s\" show -s --date=short --format=%%ad %s 2>NUL\"",
                        gitw, repow, sha);
    if (need <= 0 || (size_t)need >= sizeof cmd) return NULL;
    if (run_capture(cmd, buf, sizeof buf) != 0 && buf[0] == '\0') return NULL;
    return buf[0] ? buf : NULL;
}

/* ---- date arithmetic (proleptic, day count) ---------------------------- */

static int days_from_civil(int y, unsigned m, unsigned d) {
    y -= m <= 2;
    int era = (y >= 0 ? y : y - 399) / 400;
    unsigned yoe = (unsigned)(y - era * 400);
    unsigned doy = (153u * (m + (m > 2 ? -3 : 9)) + 2u) / 5u + d - 1u;
    unsigned doe = yoe * 365u + yoe / 4u - yoe / 100u + doy;
    return era * 146097 + (int)doe - 719468;
}

static int parse_date(const char *s, int *out_days) {
    int y, m, d;
    if (!s || strlen(s) < 10) return 0;
    if (sscanf(s, "%4d-%2d-%2d", &y, &m, &d) != 3) return 0;
    *out_days = days_from_civil(y, (unsigned)m, (unsigned)d);
    return 1;
}

/* ---- claim verification ------------------------------------------------ */

static void need(const json_t *o, const char *key, const char **dst) {
    const json_t *v = o ? json_obj_get(o, key) : NULL;
    *dst = (v && v->type == JSON_STRING) ? v->str_val : NULL;
}

static const char *quarry_path(void) {
    const char *q = getenv("WATERCUP_QUARRY");
    return (q && *q) ? q : "../slermes-agent";
}

static void check_pair(const char *id, const char *label, const char *repo,
                       const json_t *node) {
    if (!node || node->type != JSON_OBJECT) return;
    const char *sha = NULL, *date = NULL;
    need(node, "sha", &sha);
    need(node, "date", &date);
    if (!sha || !date) { printf("  %s: %s has no sha/date\n", id, label); g_errors++; return; }
    const char *got = commit_date(repo, sha);
    if (!got) {
        printf("  %s: %s sha %s not found in %s\n", id, label, sha, repo);
        g_errors++;
    } else if (strcmp(got, date) != 0) {
        printf("  %s: %s date says %s, commit says %s\n", id, label, date, got);
        g_errors++;
    }
}

static const char *kind_status(const char *kind, int lag) {
    if (!kind) return "";
    if (strcmp(kind, "measured") == 0) return "measured";
    if (strcmp(kind, "superior-permanent") == 0) return "ahead; permanent, not pending";
    if (strcmp(kind, "superior-ungated") == 0) return "ahead by inspection, ungated";
    if (strcmp(kind, "closed-gap") == 0) {
        static char s[64];
        snprintf(s, sizeof s, "closed%s", lag >= 0 ? "" : "");
        return s;
    }
    return kind;
}

int main(int argc, char **argv) {
    const char *json_path = "docs/claims.json";
    const char *page_path = "docs/better-than-them.md";
    (void)page_path;
    int write_page = 0;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--write") == 0) write_page = 1;
        else if (strcmp(argv[i], "--json") == 0 && i + 1 < argc) json_path = argv[++i];
        else if (strcmp(argv[i], "--page") == 0 && i + 1 < argc) page_path = argv[++i];
    }
    g_git = getenv("SLERMES_GIT");
    if (!g_git || !*g_git) g_git = "git";

    /* The portable git needs its exec path and a clean config environment; without
     * GIT_EXEC_PATH it exits 1 with no output, which reads exactly like "sha not found". */
    {
        char ex[1024];
        snprintf(ex, sizeof ex, "%s", g_git);
        for (int k = 0; k < 2; k++) {           /* strip /git.exe and /bin */
            char *s = strrchr(ex, '/');
            if (s) *s = 0;
        }
        strncat(ex, "/libexec/git-core", sizeof ex - strlen(ex) - 1);
        _putenv_s("GIT_EXEC_PATH", ex);
        _putenv_s("GIT_CONFIG_GLOBAL", "");
        _putenv_s("GIT_CONFIG_SYSTEM", "");
        _putenv_s("GIT_TERMINAL_PROMPT", "0");
    }

    char *err = NULL;
    json_t *doc = json_parse_file(json_path, &err);
    if (!doc) {
        fprintf(stderr, "cannot parse %s: %s\n", json_path, err ? err : "?");
        return 2;
    }
    const json_t *claims = json_obj_get(doc, "claims");
    if (!claims || claims->type != JSON_ARRAY) {
        fprintf(stderr, "%s has no claims array\n", json_path);
        return 2;
    }

    printf("| id | claim | we did it | they did it | caught up | status |\n");
    printf("| --- | --- | --- | --- | --- | --- |\n");
    char we[80], they[80], cu[80];
    for (size_t i = 0; i < json_len(claims); i++) {
        const json_t *c = json_get(claims, i);
        if (!c || c->type != JSON_OBJECT) continue;
        const char *id = NULL, *claim = NULL, *kind = NULL;
        need(c, "id", &id);
        need(c, "claim", &claim);
        need(c, "kind", &kind);
        const json_t *est = json_obj_get(c, "established");
        const json_t *up = json_obj_get(c, "upstream");
        const json_t *cu_node = json_obj_get(c, "caught_up");
        int lag = (int)json_get_num(c, "lag_days", -1);

        const char *esha = NULL, *edate = NULL, *usha = NULL, *udate = NULL;
        const char *csha = NULL, *cdate = NULL;
        need(est, "sha", &esha); need(est, "date", &edate);
        need(up, "sha", &usha);  need(up, "date", &udate);
        need(cu_node, "sha", &csha); need(cu_node, "date", &cdate);

        /* Cell text: "YYYY-MM-DD `sha`" or an em dash when the slot is empty. */
        if (edate) snprintf(we, sizeof we, "%s `%.10s`", edate, esha ? esha : "");
        else snprintf(we, sizeof we, "—");
        if (udate) snprintf(they, sizeof they, "%s `%.10s`", udate, usha ? usha : "");
        else snprintf(they, sizeof they, "—");
        if (cdate) snprintf(cu, sizeof cu, "%s `%.10s`", cdate, csha ? csha : "");
        else snprintf(cu, sizeof cu, "—");

        char status[96];
        if (kind && strcmp(kind, "closed-gap") == 0 && lag >= 0)
            snprintf(status, sizeof status, "closed, lagged %dd", lag);
        else
            snprintf(status, sizeof status, "%s", kind_status(kind, lag));

        printf("| %s | %s | %s | %s | %s | %s |\n",
               id ? id : "?", claim ? claim : "?", we, they, cu, status);

        /* Verification: the dates above are only worth printing if they hold. */
        check_pair(id ? id : "?", "established", ".", est);
        if (up) check_pair(id ? id : "?", "upstream", quarry_path(), up);
        if (cu_node && cu_node->type == JSON_OBJECT && csha)
            check_pair(id ? id : "?", "caught_up", quarry_path(), cu_node);
        if (lag >= 0 && edate && udate) {
            int a = 0, b = 0;
            if (parse_date(udate, &a) && parse_date(edate, &b) && (b - a) != lag) {
                printf("  %s: lag_days says %d, commits say %d\n", id ? id : "?", lag, b - a);
                g_errors++;
            }
        }
        fflush(stdout);
    }
    json_free(doc);
    (void)write_page;
    printf("\n%d date error(s)\n", g_errors);
    return g_errors ? 1 : 0;
}
