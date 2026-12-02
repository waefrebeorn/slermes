/* areas.c -- C11 area registry: enumerate, badge, and account for every gate area.
 *
 * An "area" is the join of four artefacts:
 *   tests/fixtures/<area>.jsonl        cases (input + baked reference answers)
 *   tests/t_port_<area>.c              the C harness that answers them
 *   tests/oracle_<area>.py             the reference runner (legacy)
 *   .testbin/expected/<area>.expected  recorded verdict + answers
 *
 * Badges, first match wins:
 *   STALE     fixture newer than its expected (a stale GREEN is the lie to catch)
 *   GREEN     graded=green         RED   graded=red        NOPY  graded=nopy
 *   UNGRADED  expected present, no grading
 *   HARNESS   harness, no expected yet
 *   QUARANTINED  the reference was removed upstream: the oracle is in tests/oracle_quarantine/
 *              because nothing it measures can be re-derived. Not red, not port debt -- a
 *              withdrawn claim. Counted apart from RED so "measured and diverging" and "not
 *              measurable at all" never share a number.
 *   NOORACLE  harness, no oracle script
 *   ORPHAN    fixture, no harness
 *   ORACLE_ONLY  script only
 *
 * MEASURED, and it changed the design: opening every .expected costs ~300 ms on Windows and
 * dominates everything. Against a Python doing the same opens it was 312 ms vs 265 ms -- the C
 * was NOT faster, because that job is I/O, not computation. Hence two modes:
 *
 *   ./.testbin/areas.exe --scan --write-index .testbin/areas.tsv   (slow, authoritative)
 *   ./.testbin/areas.exe --from-index .testbin/areas.tsv           (fast, one file read)
 *
 * The speed comes from not doing the work per invocation, not from the language.
 *
 * Build: gcc -std=c11 -O2 -Wall -Wextra -Werror tools/areas.c -o .testbin/areas.exe
 */
#define _CRT_SECURE_NO_WARNINGS
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define MAXA 4096
#define NAMELEN 256
#define PATHLEN 2048
#define NLABELS 13

/* TOOLING: an oracle that measures the measurement itself (drift, health, stubkit, load_audit,
 * drift_allowlist), listed in tests/tool_oracles.txt. It has no port to compare and never will, so
 * counting it as ORACLE_ONLY made the census read like five missing ports that nobody could name. */
static const char *LABELS[NLABELS] = {"STALE", "GREEN", "RED", "NOPY", "UNGRADED",
                                      "HARNESS", "NOORACLE", "ORPHAN", "ORACLE_ONLY",
                                      "QUARANTINED", "TOOLING", "STUBHARNESS", "DEAD_REFERENCE"};

typedef struct {
    char name[NAMELEN];
    char graded[64];
    int has_fixture, has_harness, has_oracle, has_expected, quarantined, is_tool, is_stub;
    int dead_reference;
    long cases, rows;
    long long fixture_mtime, expected_mtime;
    const char *badge;
} area_t;

static area_t g_a[MAXA];
static int g_n = 0;
static int g_counts = 0;

static int ends_with(const char *s, const char *suf) {
    size_t a = strlen(s), b = strlen(suf);
    return a >= b && strcmp(s + a - b, suf) == 0;
}

static area_t *slot(const char *name) {
    for (int i = 0; i < g_n; i++)
        if (!strcmp(g_a[i].name, name)) return &g_a[i];
    if (g_n >= MAXA) return NULL;
    area_t *a = &g_a[g_n++];
    memset(a, 0, sizeof *a);
    snprintf(a->name, sizeof a->name, "%s", name);
    return a;
}

static int strip_name(const char *f, const char *pre, const char *suf, char *out, size_t osz) {
    if (!ends_with(f, suf) || strncmp(f, pre, strlen(pre))) return 0;
    size_t n = strlen(f) - strlen(pre) - strlen(suf);
    if (!n || n >= osz) return 0;
    memcpy(out, f + strlen(pre), n);
    out[n] = '\0';
    return 1;
}

static long long mtime_of(const char *p) {
    struct stat st;
    return stat(p, &st) == 0 ? (long long)st.st_mtime : 0;
}

static long count_lines(const char *p) {
    FILE *f = fopen(p, "rb");
    if (!f) return -1;
    long n = 0;
    int c, prev = '\n';
    while ((c = fgetc(f)) != EOF) { if (c == '\n') n++; prev = c; }
    if (prev != '\n') n++;
    fclose(f);
    return n;
}

/* Header only unless --counts: reading whole .expected bodies is the expensive part. */
static void read_expected_header(const char *p, area_t *a) {
    FILE *f = fopen(p, "rb");
    if (!f) return;
    char line[512];
    int in_body = 0;
    long rows = 0;
    while (fgets(line, sizeof line, f)) {
        if (!in_body) {
            if (!strncmp(line, "graded=", 7)) {
                char *nl = strpbrk(line + 7, "\r\n");
                if (nl) *nl = '\0';
                snprintf(a->graded, sizeof a->graded, "%.63s", line + 7);
            }
            if (!strncmp(line, "--stdout--", 10)) {
                in_body = 1;
                if (!g_counts) break;
            }
            continue;
        }
        if (line[0] == '{') rows++;
    }
    fclose(f);
    a->rows = rows;
}

static const char *badge_for(const area_t *a) {
    /* First: a quarantined area may still carry an .expected from before its reference was
     * removed, and grading that stale file would report GREEN or RED for a gate nobody can
     * re-derive. The quarantine wins over every other badge. */
    if (a->quarantined) return "QUARANTINED";
    if (a->has_expected) {
        if (a->expected_mtime && a->fixture_mtime > a->expected_mtime) return "STALE";
        if (!strcmp(a->graded, "green")) return "GREEN";
        if (!strcmp(a->graded, "red")) return "RED";
        if (!strcmp(a->graded, "nopy")) return "NOPY";
        return "UNGRADED";
    }
    /* A harness whose first line says "AUTO-GENERATED oracle harness" (tests/gen_oracle.py) prints constants:
     * its printf has no conversion for the value it "reports", so it says ret=0 whatever the port does.
     * Counting those as NOORACLE made 60 areas look one fixture away from being measured. */
    if (a->is_stub) return "STUBHARNESS";
    /* The Python this area ports is not in the reference at all (tests/mark_dead_reference.py writes the
     * marker from the PoP audit). NOORACLE implies "one fixture away from measured", which is false here:
     * there is nothing to grade against, so writing an oracle is not the missing step. */
    if (a->dead_reference) return "DEAD_REFERENCE";
    if (a->has_harness) return a->has_oracle ? "HARNESS" : "NOORACLE";
    if (a->has_fixture) return "ORPHAN";
    if (a->is_tool) return "TOOLING";
    return "ORACLE_ONLY";
}

static void scan(const char *root) {
    char dir[PATHLEN], path[PATHLEN + NAMELEN + 8], name[NAMELEN];
    DIR *d;
    struct dirent *e;

    snprintf(dir, sizeof dir, "%s/tests/fixtures", root);
    if ((d = opendir(dir))) {
        while ((e = readdir(d))) {
            if (!strip_name(e->d_name, "", ".jsonl", name, sizeof name)) continue;
            area_t *a = slot(name);
            if (!a) continue;
            a->has_fixture = 1;
            snprintf(path, sizeof path, "%s/%s", dir, e->d_name);
            a->fixture_mtime = mtime_of(path);
            if (g_counts) a->cases = count_lines(path);
        }
        closedir(d);
    }

    snprintf(path, sizeof path, "%s/tests/tool_oracles.txt", root);
    {                                                /* always: the badge depends on it, not the counts */
        FILE *tf = fopen(path, "r");
        if (tf) {
            char tline[NAMELEN];
            while (fgets(tline, sizeof tline, tf)) {
                char *hash = strchr(tline, '#');
                if (hash) *hash = 0;
                char *b = tline;
                while (*b == ' ' || *b == '	') b++;
                size_t bl = strlen(b);
                while (bl && (b[bl - 1] == ' ' || b[bl - 1] == 9 || b[bl - 1] == 10 || b[bl - 1] == 13))
                    b[--bl] = 0;
                if (!bl) continue;
                area_t *ta = slot(b);
                if (ta) ta->is_tool = 1;
            }
            fclose(tf);
        }
    }

    snprintf(dir, sizeof dir, "%s/.testbin/dead_reference", root);
    if ((d = opendir(dir))) {
        while ((e = readdir(d))) {
            if (e->d_name[0] == '.') continue;
            area_t *a = slot(e->d_name);
            if (a) a->dead_reference = 1;
        }
        closedir(d);
    }

    snprintf(dir, sizeof dir, "%s/tests", root);
    if ((d = opendir(dir))) {
        while ((e = readdir(d))) {
            if (strip_name(e->d_name, "t_port_", ".c", name, sizeof name)) {
                area_t *a = slot(name);
                if (a) {
                    a->has_harness = 1;
                    snprintf(path, sizeof path, "%s/%s", dir, e->d_name);
                    FILE *hf = fopen(path, "r");
                    if (hf) {
                        char head[256];
                        size_t got = fread(head, 1, sizeof head - 1, hf);
                        head[got] = 0;
                        fclose(hf);
                        if (strstr(head, "AUTO-GENERATED oracle harness")) a->is_stub = 1;
                    }
                }
            } else if (strip_name(e->d_name, "oracle_", ".py", name, sizeof name)) {
                area_t *a = slot(name);
                if (a) a->has_oracle = 1;
            }
        }
        closedir(d);
    }

    /* Quarantined oracles: the reference was removed upstream. Both the oracle and its fixture
     * live under tests/oracle_quarantine/, so finding the script is enough to mark the area. */
    snprintf(dir, sizeof dir, "%s/tests/oracle_quarantine", root);
    if ((d = opendir(dir))) {
        while ((e = readdir(d))) {
            if (!strip_name(e->d_name, "oracle_", ".py", name, sizeof name)) continue;
            area_t *a = slot(name);
            if (a) a->quarantined = 1;
        }
        closedir(d);
    }

    snprintf(dir, sizeof dir, "%s/tests/oracle_quarantine/fixtures", root);
    if ((d = opendir(dir))) {
        while ((e = readdir(d))) {
            if (!strip_name(e->d_name, "", ".jsonl", name, sizeof name)) continue;
            area_t *a = slot(name);
            if (a) a->quarantined = 1;
        }
        closedir(d);
    }

    snprintf(dir, sizeof dir, "%s/.testbin/expected", root);
    if ((d = opendir(dir))) {
        while ((e = readdir(d))) {
            if (!strip_name(e->d_name, "", ".expected", name, sizeof name)) continue;
            area_t *a = slot(name);
            if (!a) continue;
            a->has_expected = 1;
            snprintf(path, sizeof path, "%s/%s", dir, e->d_name);
            a->expected_mtime = mtime_of(path);
            read_expected_header(path, a);
        }
        closedir(d);
    }

    for (int i = 0; i < g_n; i++) g_a[i].badge = badge_for(&g_a[i]);
}

static void write_index(const char *path) {
    FILE *o = fopen(path, "wb");
    if (!o) return;
    fprintf(o, "area\tbadge\tcases\trows\tgraded\tfixture\tharness\toracle\texpected\n");
    for (int i = 0; i < g_n; i++)
        /* An empty field breaks sscanf's %[^\t] -- it needs at least one character -- so the
         * empty grading is written as "-" and read back as "". Without this, every NOORACLE
         * row vanished from the index: 2,843 areas in, 2,505 out. */
        fprintf(o, "%s\t%s\t%ld\t%ld\t%s\t%d\t%d\t%d\t%d\n", g_a[i].name,
                g_a[i].badge ? g_a[i].badge : "?", g_a[i].cases, g_a[i].rows,
                g_a[i].graded[0] ? g_a[i].graded : "-",
                g_a[i].has_fixture, g_a[i].has_harness, g_a[i].has_oracle, g_a[i].has_expected);
    fclose(o);
}

static int read_index(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    char line[512];
    if (!fgets(line, sizeof line, f)) { fclose(f); return 0; }
    while (fgets(line, sizeof line, f)) {
        char name[NAMELEN], badge[32], graded[64];
        long cases = 0, rows = 0;
        int hf = 0, hh = 0, ho = 0, he = 0;
        if (sscanf(line, "%255[^\t]\t%31[^\t]\t%ld\t%ld\t%63[^\t]\t%d\t%d\t%d\t%d",
                   name, badge, &cases, &rows, graded, &hf, &hh, &ho, &he) != 9) continue;
        area_t *a = slot(name);
        if (!a) continue;
        a->cases = cases;
        a->rows = rows;
        a->has_fixture = hf; a->has_harness = hh; a->has_oracle = ho; a->has_expected = he;
        snprintf(a->graded, sizeof a->graded, "%s", strcmp(graded, "-") == 0 ? "" : graded);
        for (int k = 0; k < NLABELS; k++)
            if (!strcmp(badge, LABELS[k])) a->badge = LABELS[k];
    }
    fclose(f);
    return 1;
}

int main(int argc, char **argv) {
    const char *root = ".", *only = NULL, *index_out = NULL, *index_in = NULL;
    int quiet = 0, scanned = 0;

    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--root") && i + 1 < argc) root = argv[++i];
        else if (!strcmp(argv[i], "--badge") && i + 1 < argc) only = argv[++i];
        else if (!strcmp(argv[i], "--write-index") && i + 1 < argc) index_out = argv[++i];
        else if (!strcmp(argv[i], "--from-index") && i + 1 < argc) index_in = argv[++i];
        else if (!strcmp(argv[i], "--counts")) g_counts = 1;
        else if (!strcmp(argv[i], "--quiet")) quiet = 1;
    }

    if (!(index_in && read_index(index_in))) {
        scan(root);
        scanned = 1;
    }

    long totals[NLABELS];
    memset(totals, 0, sizeof totals);
    for (int i = 0; i < g_n; i++)
        for (int k = 0; k < NLABELS; k++)
            if (g_a[i].badge && !strcmp(g_a[i].badge, LABELS[k])) totals[k]++;

    if (!quiet) {
        for (int i = 0; i < g_n; i++) {
            if (only && (!g_a[i].badge || strcmp(g_a[i].badge, only))) continue;
            printf("%-11s %-44s cases=%-5ld rows=%-5ld %s\n", g_a[i].badge ? g_a[i].badge : "?",
                   g_a[i].name, g_a[i].cases, g_a[i].rows, g_a[i].graded);
        }
    }
    printf("areas=%d", g_n);
    for (int k = 0; k < NLABELS; k++)
        if (totals[k]) printf("  %s=%ld", LABELS[k], totals[k]);
    printf("\n");

    if (index_out && scanned) {
        write_index(index_out);
        printf("wrote %s\n", index_out);
    }
    return 0;
}
