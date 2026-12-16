/* grade.c -- C11 red-area classifier.
 *
 * For every area badged RED, run the harness, feed its stdout to the oracle, and record WHY the
 * reference disagreed:
 *
 *   RAISE:<ExcName>   the oracle itself crashed (its own defect, not the port's)
 *   DIFF              a genuine answer difference
 *   NOORACLE          harness exists, no oracle file
 *   SILENT            oracle produced no verdict line
 *
 * This is the difference between "364 areas are red" and "here are the 40 that are actually the
 * port's fault". Python drivers cannot do this cheaply: each oracle is a Python process, and the
 * classification loop multiplies interpreter starts by area count.
 *
 * Build: gcc -std=c11 -O2 -Wall -Wextra -Werror tools/grade.c -o .testbin/grade.exe
 * Use:   ./.testbin/grade.exe [--root DIR] [--index PATH] [--py PATH] [--only AREA] [--jobs N]
 * Out:   TSV on stdout: area, mismatches, cause, first-detail
 */
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define PATHLEN 2048
#define MAXROWS 4096
#define LINELEN 4096



typedef struct { char name[256]; char badge[32]; } row_t;
static row_t g_rows[MAXROWS];
static int g_n = 0;

/* cmd.exe reads '/' in a quoted path as a switch separator, so every path handed to a
 * command line is converted to backslashes first. Same trap that made the git lookups in
 * tools/claims.c return nothing. */
static void to_win(const char *in, char *out, size_t osz) {
    size_t i = 0;
    for (; in[i] && i + 1 < osz; i++) out[i] = (in[i] == '/') ? '\\' : in[i];
    out[i] = '\0';
}

static int exists(const char *p) {
    struct stat st;
    return stat(p, &st) == 0;
}

/* Read area/badge pairs from areas.tsv (skip header). */
static int load_index(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    char line[512];
    if (!fgets(line, sizeof line, f)) { fclose(f); return 0; }
    while (fgets(line, sizeof line, f) && g_n < MAXROWS) {
        char *tab = strchr(line, '\t');
        if (!tab) continue;
        size_t n = (size_t)(tab - line);
        if (n >= sizeof g_rows[0].name) n = sizeof g_rows[0].name - 1;
        memcpy(g_rows[g_n].name, line, n);
        g_rows[g_n].name[n] = '\0';
        char *b = tab + 1, *t2 = strchr(b, '\t');
        size_t m = t2 ? (size_t)(t2 - b) : strlen(b);
        if (m >= sizeof g_rows[0].badge) m = sizeof g_rows[0].badge - 1;
        memcpy(g_rows[g_n].badge, b, m);
        g_rows[g_n].badge[m] = '\0';
        g_n++;
    }
    fclose(f);
    return 1;
}

/* Run a command and copy its stdout to `dest`. Uses _popen in read mode with INPUT
 * redirection only: redirecting stdout through system() proved unreliable here (the harness
 * exits 0 by hand and the same command reported failure), while a pipe is well defined. */
static int run_to(const char *cmd, const char *dest) {
    FILE *p = _popen(cmd, "rb");
    if (!p) return 0;
    FILE *o = fopen(dest, "wb");
    if (!o) { _pclose(p); return 0; }
    char buf[65536];
    size_t n;
    while ((n = fread(buf, 1, sizeof buf, p)) > 0) fwrite(buf, 1, n, o);
    fclose(o);
    _pclose(p);
    return 1;
}

/* First exception named in an oracle transcript: "__raise__": "Name". */
static void first_raise(const char *path, char *out, size_t osz) {
    out[0] = '\0';
    FILE *f = fopen(path, "rb");
    if (!f) return;
    char line[LINELEN];
    while (fgets(line, sizeof line, f)) {
        char *r = strstr(line, "__raise__");
        if (!r) continue;
        char *q1 = strchr(r, ':');
        if (!q1) continue;
        char *q2 = strchr(q1, '"');
        if (!q2) continue;
        char *q3 = strchr(q2 + 1, '"');
        if (!q3) continue;
        size_t n = (size_t)(q3 - q2 - 1);
        if (n >= osz) n = osz - 1;
        memcpy(out, q2 + 1, n);
        out[n] = '\0';
        break;
    }
    fclose(f);
}

int main(int argc, char **argv) {
    const char *root = ".";
    const char *index = ".testbin/areas.tsv";
    const char *py = getenv("WATERCUP_PYTHON");
    if (!py || !*py) py = exists("../slermes-agent/.venv/Scripts/python.exe") ? "../slermes-agent/.venv/Scripts/python.exe" : "python";
    const char *only = NULL;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--root") && i + 1 < argc) root = argv[++i];
        else if (!strcmp(argv[i], "--index") && i + 1 < argc) index = argv[++i];
        else if (!strcmp(argv[i], "--py") && i + 1 < argc) py = argv[++i];
        else if (!strcmp(argv[i], "--only") && i + 1 < argc) only = argv[++i];
    }

    if (!load_index(index)) {
        fprintf(stderr, "cannot read %s (run: areas.exe --scan --write-index %s)\n", index, index);
        return 2;
    }

    char cmd[PATHLEN * 3], exe[PATHLEN], fixture[PATHLEN], oracle[PATHLEN];
    char harness_out[PATHLEN], verdict[PATHLEN], detail[256];

    printf("area\tmismatches\tcause\tdetail\n");
    for (int i = 0; i < g_n; i++) {
        if (strcmp(g_rows[i].badge, "RED")) continue;
        if (only && strcmp(g_rows[i].name, only)) continue;

        snprintf(exe, sizeof exe, "%s/.testbin/bake_all/%s.exe", root, g_rows[i].name);
        snprintf(fixture, sizeof fixture, "%s/tests/fixtures/%s.jsonl", root, g_rows[i].name);
        snprintf(oracle, sizeof oracle, "%s/tests/oracle_%s.py", root, g_rows[i].name);
        snprintf(harness_out, sizeof harness_out, "%s/.testbin/grade_%s.out", root, g_rows[i].name);
        snprintf(verdict, sizeof verdict, "%s/.testbin/grade_%s.verdict", root, g_rows[i].name);

        if (!exists(exe) || !exists(fixture)) {
            printf("%s\t-\tNOBINARY\t%s.exe or fixture missing\n", g_rows[i].name, g_rows[i].name);
            continue;
        }
        if (!exists(oracle)) {
            printf("%s\t-\tNOORACLE\toracle_%s.py absent\n", g_rows[i].name, g_rows[i].name);
            continue;
        }

        {
            char wexe[PATHLEN], wfx[PATHLEN];
            to_win(exe, wexe, sizeof wexe);
            to_win(fixture, wfx, sizeof wfx);
            snprintf(cmd, sizeof cmd, "\"\"%s\" < \"%s\"\"", wexe, wfx);
        }
        if (!run_to(cmd, harness_out)) {
            printf("%s\t-\tHARNESS_FAIL\tcould not run\n", g_rows[i].name);
            continue;
        }
        char errfile[PATHLEN];
        snprintf(errfile, sizeof errfile, "%s/.testbin/grade_%s.err", root, g_rows[i].name);
        {
            char wpy[PATHLEN], wor[PATHLEN], wout[PATHLEN], werr[PATHLEN];
            to_win(py, wpy, sizeof wpy);
            to_win(oracle, wor, sizeof wor);
            to_win(harness_out, wout, sizeof wout);
            to_win(errfile, werr, sizeof werr);
            /* stderr is kept: without it a no-verdict area is indistinguishable from a silent
             * one, and 186 of them were exactly that. */
            snprintf(cmd, sizeof cmd, "\"\"%s\" \"%s\" < \"%s\" 2>\"%s\"\"", wpy, wor, wout, werr);
        }
        run_to(cmd, verdict);   /* non-zero exit is the normal red case, the verdict line is what matters */

        /* Last line of the transcript is the verdict. */
        long mism = -1;
        char last[LINELEN] = "";
        FILE *f = fopen(verdict, "rb");
        if (f) {
            char line[LINELEN];
            while (fgets(line, sizeof line, f)) {
                char *p = line;
                while (*p == ' ' || *p == '\t') p++;
                if (*p) snprintf(last, sizeof last, "%s", p);
            }
            fclose(f);
        }
        char *mm = strstr(last, " mismatches");
        if (mm) {
            /* walk back to the number */
            char *q = mm;
            while (q > last && (q[-1] >= '0' && q[-1] <= '9')) q--;
            mism = atol(q);
        }
        first_raise(verdict, detail, sizeof detail);
        /* A stale index keeps badging a fixed area RED; grade used to call that "DIFF" ("answer differs")
         * with 0 mismatches, which reads as a real answer change and sent reruns chasing nothing. 0
         * mismatches is a match: name the cause for what it is. */
        const char *cause = mism < 0 ? "SILENT"
                          : (detail[0] ? "RAISE" : (mism == 0 ? "OK" : "DIFF"));
        if (!detail[0]) {
            if (mism < 0) detail[0] = '\0';
            else if (mism == 0)
                snprintf(detail, sizeof detail,
                         "answer matches (index is stale: areas --scan --write-index .testbin/areas.tsv)");
            else snprintf(detail, sizeof detail, "answer differs");
        }
        if (mism < 0) {
            /* First non-empty stderr line carries the real reason. */
            FILE *e = fopen(errfile, "rb");
            if (e) {
                char el[LINELEN];
                while (fgets(el, sizeof el, e)) {
                    char *q = el;
                    while (*q == ' ' || *q == '\t' || *q == '\r' || *q == '\n') q++;
                    if (*q) snprintf(detail, sizeof detail, "%.180s", q);   /* keep the LAST line: the exception */
                }
                fclose(e);
            }
        }
        printf("%s\t%ld\t%s\t%s\n", g_rows[i].name, mism, cause, detail);
        fflush(stdout);
    }
    return 0;
}
