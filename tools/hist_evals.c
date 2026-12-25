/* hist_evals.c -- C11: turn Hermes/Agentastic history into evals.
 *
 * The live agent history on this box is plain text under
 * %LOCALAPPDATA%\hermes\logs (agent.log*, errors.log*). This tool does three
 * jobs in one process, with no interpreter:
 *
 *   mine     scan the logs for recurrent failure families and their counts
 *   list     enumerate evals/history/cases/*.json
 *   check    validate each case against the base environment and mined evidence
 *   verdict  score one baseline or fix run against its failure/fix signals
 *   plan     print one bounded command per case (used by run_evals.sh)
 *
 * A gate is green only when a verdict says MATCH on inputs that move the
 * answer. When no agent run was made the only honest word is UNPROVEN.
 *
 * Build: gcc -std=c11 -O2 -Wall -Wextra -o .testbin/hist_evals.exe tools/hist_evals.c
 * Use:   ./.testbin/hist_evals.exe mine --dir LOGDIR
 *        ./.testbin/hist_evals.exe check --root evals/history
 *        ./.testbin/hist_evals.exe verdict --case FILE --phase baseline|fix --output FILE
 * Exit:  0 ok, 1 any MISMATCH/GATE DEFECT, 2 usage or I/O error
 */
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <dirent.h>
#include <sys/stat.h>
#endif

#define PATHLEN 2048
#define LINELEN 8192
#define MAXFILES 64
#define MAXCASES 64
#define MAXFAMILIES 16
#define TEXTMAX (1024 * 1024)

typedef struct {
    const char *pattern;
    long count;
    char example[320];
    int have_example;
} family_t;

static family_t g_fam[MAXFAMILIES];
static int g_nfam = 0;

static void oom(void) {
    fputs("hist_evals: out of memory\n", stderr);
    exit(2);
}

static char *xstrdup(const char *s) {
    size_t n = strlen(s) + 1;
    char *p = (char *)malloc(n);
    if (!p) oom();
    memcpy(p, s, n);
    return p;
}

static int file_exists(const char *path) {
#ifdef _WIN32
    DWORD a = GetFileAttributesA(path);
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
#else
    struct stat st;
    return stat(path, &st) == 0 && S_ISREG(st.st_mode);
#endif
}

static void join_path(char *out, size_t osz, const char *dir, const char *name) {
    size_t n = strlen(dir);
    char sep = '/';
#ifdef _WIN32
    sep = '\\';
#endif
    if (n > 0 && (dir[n - 1] == '/' || dir[n - 1] == '\\'))
        snprintf(out, osz, "%s%s", dir, name);
    else
        snprintf(out, osz, "%s%c%s", dir, sep, name);
}

static const char *base_name(const char *path) {
    const char *a = strrchr(path, '/');
    const char *b = strrchr(path, '\\');
    if (!a) a = b;
    else if (b && b > a) a = b;
    return a ? a + 1 : path;
}

static void add_family(const char *pattern) {
    if (g_nfam >= MAXFAMILIES) return;
    g_fam[g_nfam].pattern = pattern;
    g_fam[g_nfam].count = 0;
    g_fam[g_nfam].example[0] = '\0';
    g_fam[g_nfam].have_example = 0;
    g_nfam++;
}

static void init_families(void) {
    add_family("Background review denied non-whitelisted tool");
    add_family("Tool memory returned error");
    add_family("Refusing background curator patch");
    add_family("hit its timeout");
    add_family("lifecycle guard could not scan");
    add_family("session kernel failed");
    add_family("No module named 'hermes_cli");
    add_family("No matches found (not an error)");
}

static int is_log_name(const char *name) {
    return strncmp(name, "agent.log", 9) == 0 || strncmp(name, "errors.log", 10) == 0;
}

static size_t list_files(const char *dir, const char *const *prefixes,
                         size_t nprefix, char **out, size_t max) {
    size_t n = 0;
#ifdef _WIN32
    WIN32_FIND_DATAA fd;
    char pattern[PATHLEN];
    join_path(pattern, sizeof(pattern), dir, "*");
    HANDLE h = FindFirstFileA(pattern, &fd);
    if (h == INVALID_HANDLE_VALUE) return 0;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        int ok = 0;
        if (!prefixes) ok = is_log_name(fd.cFileName);
        else for (size_t i = 0; i < nprefix; i++)
            if (strncmp(fd.cFileName, prefixes[i], strlen(prefixes[i])) == 0) ok = 1;
        if (ok && n < max) {
            char full[PATHLEN];
            join_path(full, sizeof(full), dir, fd.cFileName);
            out[n++] = xstrdup(full);
        }
    } while (FindNextFileA(h, &fd));
    FindClose(h);
#else
    DIR *d = opendir(dir);
    if (!d) return 0;
    struct dirent *e;
    while ((e = readdir(d)) != NULL && n < max) {
        int ok = 0;
        if (!prefixes) ok = is_log_name(e->d_name);
        else for (size_t i = 0; i < nprefix; i++)
            if (strncmp(e->d_name, prefixes[i], strlen(prefixes[i])) == 0) ok = 1;
        if (!ok) continue;
        char full[PATHLEN];
        join_path(full, sizeof(full), dir, e->d_name);
        if (file_exists(full)) out[n++] = xstrdup(full);
    }
    closedir(d);
#endif
    return n;
}

static int cmp_str(const void *a, const void *b) {
    return strcmp(*(const char *const *)a, *(const char *const *)b);
}

static void trim_line(char *s) {
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r')) s[--n] = '\0';
}

static int mine_dir(const char *dir, int verbose) {
    char *files[MAXFILES];
    size_t nf = list_files(dir, NULL, 0, files, MAXFILES);
    if (nf == 0) {
        fprintf(stderr, "hist_evals mine: no agent.log*/errors.log* in %s\n", dir);
        return 2;
    }
    qsort(files, nf, sizeof(files[0]), cmp_str);
    for (size_t i = 0; i < nf; i++) {
        FILE *f = fopen(files[i], "rb");
        if (!f) continue;
        char line[LINELEN];
        while (fgets(line, sizeof(line), f)) {
            trim_line(line);
            for (int k = 0; k < g_nfam; k++) {
                if (strstr(line, g_fam[k].pattern)) {
                    g_fam[k].count++;
                    if (!g_fam[k].have_example) {
                        size_t n = strlen(line);
                        if (n >= sizeof(g_fam[k].example)) n = sizeof(g_fam[k].example) - 1;
                        memcpy(g_fam[k].example, line, n);
                        g_fam[k].example[n] = '\0';
                        g_fam[k].have_example = 1;
                    }
                }
            }
        }
        fclose(f);
        free(files[i]);
    }
    if (verbose) {
        printf("family\tcount\n");
        for (int k = 0; k < g_nfam; k++)
            printf("%s\t%ld\n", g_fam[k].pattern, g_fam[k].count);
    }
    return 0;
}

static long measured_family(const char *pattern) {
    for (int k = 0; k < g_nfam; k++)
        if (strcmp(g_fam[k].pattern, pattern) == 0) return g_fam[k].count;
    return -1;
}

static char *read_text(const char *path, size_t *out_len) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return NULL; }
    long sz = ftell(f);
    if (sz < 0) { fclose(f); return NULL; }
    if ((size_t)sz > TEXTMAX) sz = TEXTMAX;
    rewind(f);
    char *buf = (char *)malloc((size_t)sz + 1);
    if (!buf) { fclose(f); oom(); }
    size_t rd = fread(buf, 1, (size_t)sz, f);
    buf[rd] = '\0';
    fclose(f);
    if (out_len) *out_len = rd;
    return buf;
}

static int find_json_str(const char *buf, const char *key, char *out, size_t osz) {
    char needle[128];
    snprintf(needle, sizeof(needle), "\"%s\"", key);
    const char *p = strstr(buf, needle);
    if (!p) return 0;
    p += strlen(needle);
    while (*p && *p != ':') p++;
    if (*p != ':') return 0;
    p++;
    while (*p && isspace((unsigned char)*p)) p++;
    if (*p != '"') return 0;
    p++;
    size_t o = 0;
    while (*p && *p != '"' && o + 1 < osz) {
        if (*p == '\\') {
            p++;
            char c = *p;
            if (c == 'n') c = '\n';
            else if (c == 't') c = '\t';
            else if (c == 'r') c = '\r';
            if (c) out[o++] = c;
        } else {
            out[o++] = *p;
        }
        if (*p) p++;
    }
    out[o] = '\0';
    return 1;
}

static long find_json_int(const char *buf, const char *key) {
    char needle[128];
    snprintf(needle, sizeof(needle), "\"%s\"", key);
    const char *p = strstr(buf, needle);
    if (!p) return -1;
    p += strlen(needle);
    while (*p && *p != ':') p++;
    if (*p != ':') return -1;
    p++;
    while (*p && isspace((unsigned char)*p)) p++;
    return strtol(p, NULL, 10);
}

typedef struct {
    char id[128];
    char family[160];
    char skill[256];
    char failure_signature[256];
    char fix_signal[256];
} case_t;

static int load_case(const char *path, case_t *c) {
    char *buf = read_text(path, NULL);
    if (!buf) return 0;
    memset(c, 0, sizeof(*c));
    int ok = find_json_str(buf, "id", c->id, sizeof(c->id))
          && find_json_str(buf, "family", c->family, sizeof(c->family))
          && find_json_str(buf, "skill", c->skill, sizeof(c->skill))
          && find_json_str(buf, "failure_signature", c->failure_signature, sizeof(c->failure_signature))
          && find_json_str(buf, "fix_signal", c->fix_signal, sizeof(c->fix_signal));
    free(buf);
    return ok;
}

static int cmd_list(const char *root) {
    char cdir[PATHLEN];
    join_path(cdir, sizeof(cdir), root, "cases");
    char *files[MAXCASES];
    const char *prefix[] = { "" };
    size_t n = list_files(cdir, prefix, 1, files, MAXCASES);
    qsort(files, n, sizeof(files[0]), cmp_str);
    printf("id\tfamily\tskill\n");
    for (size_t i = 0; i < n; i++) {
        if (strlen(files[i]) < 5 || strcmp(files[i] + strlen(files[i]) - 5, ".json") != 0) {
            free(files[i]);
            continue;
        }
        case_t c;
        if (load_case(files[i], &c))
            printf("%s\t%s\t%s\n", c.id, c.family, c.skill);
        else
            printf("%s\t<malformed>\t\n", base_name(files[i]));
        free(files[i]);
    }
    return 0;
}

static int cmd_check(const char *root, const char *logdir, int limit) {
    char cdir[PATHLEN];
    join_path(cdir, sizeof(cdir), root, "cases");
    char *files[MAXCASES];
    const char *prefix[] = { "" };
    size_t n = list_files(cdir, prefix, 1, files, MAXCASES);
    qsort(files, n, sizeof(files[0]), cmp_str);

    int bad = 0, checked = 0;
    int have_logs = (logdir && *logdir && mine_dir(logdir, 0) == 0);
    printf("id\trecorded\tmeasured\tverdict\n");
    for (size_t i = 0; i < n && (limit <= 0 || checked < limit); i++) {
        if (strlen(files[i]) < 5 || strcmp(files[i] + strlen(files[i]) - 5, ".json") != 0) {
            free(files[i]);
            continue;
        }
        checked++;
        case_t c;
        if (!load_case(files[i], &c)) {
            printf("%s\t-\t-\tGATE DEFECT\n", base_name(files[i]));
            bad++;
            free(files[i]);
            continue;
        }
        char *raw = read_text(files[i], NULL);
        long rec = raw ? find_json_int(raw, "evidence_count") : -1;
        free(raw);

        char p1[PATHLEN], p2[PATHLEN], p3[PATHLEN];
        join_path(p1, sizeof(p1), root, "agent.md");
        join_path(p2, sizeof(p2), root, "system_prompt.md");
        join_path(p3, sizeof(p3), root, c.skill);
        long meas = have_logs ? measured_family(c.family) : -1;

        const char *verdict;
        if (!file_exists(p1) || !file_exists(p2) || !file_exists(p3))
            verdict = "GATE DEFECT";
        else if (have_logs && meas == 0)
            verdict = "MISMATCH";
        else if (!have_logs)
            verdict = "UNPROVEN";
        else
            verdict = "MATCH";
        if (strcmp(verdict, "MATCH") != 0) bad++;
        printf("%s\t%ld\t%ld\t%s\n", c.id, rec, meas, verdict);
        free(files[i]);
    }
    return bad ? 1 : 0;
}

static int cmd_verdict(const char *case_path, const char *phase, const char *out_path) {
    case_t c;
    if (!load_case(case_path, &c)) {
        fprintf(stderr, "hist_evals verdict: cannot read case %s\n", case_path);
        return 2;
    }
    char *out = read_text(out_path, NULL);
    if (!out) {
        fprintf(stderr, "hist_evals verdict: cannot read output %s\n", out_path);
        return 2;
    }
    int has_fail = strstr(out, c.failure_signature) != NULL;
    int has_fix = strstr(out, c.fix_signal) != NULL;
    free(out);

    if (strcmp(phase, "baseline") == 0) {
        printf("%s\tbaseline\t%s\n", c.id, has_fail ? "MATCH" : "MISMATCH");
        return has_fail ? 0 : 1;
    }
    if (strcmp(phase, "fix") == 0) {
        const char *v = (!has_fail && has_fix) ? "MATCH" : "MISMATCH";
        printf("%s\tfix\t%s\n", c.id, v);
        return strcmp(v, "MATCH") == 0 ? 0 : 1;
    }
    fprintf(stderr, "hist_evals verdict: phase must be baseline or fix\n");
    return 2;
}

static int cmd_plan(const char *root, const char *agent_bin) {
    char cdir[PATHLEN];
    join_path(cdir, sizeof(cdir), root, "cases");
    char *files[MAXCASES];
    const char *prefix[] = { "" };
    size_t n = list_files(cdir, prefix, 1, files, MAXCASES);
    qsort(files, n, sizeof(files[0]), cmp_str);
    for (size_t i = 0; i < n; i++) {
        if (strlen(files[i]) < 5 || strcmp(files[i] + strlen(files[i]) - 5, ".json") != 0) {
            free(files[i]);
            continue;
        }
        case_t c;
        if (load_case(files[i], &c))
            printf("timeout 55 %s exec --ephemeral --json --dangerously-bypass-approvals-and-sandbox -C \"<envdir>/%s\" -o \"<envdir>/%s.out\" \"<prompt from %s>\"\n",
                   agent_bin, c.id, c.id, base_name(files[i]));
        free(files[i]);
    }
    return 0;
}

static void usage(void) {
    fputs("Usage: hist_evals <mine|list|check|verdict|plan> [options]\n"
          "  mine    --dir LOGDIR [--out FILE]\n"
          "  list    [--root evals/history]\n"
          "  check   [--root evals/history] [--dir LOGDIR] [--limit N]\n"
          "  verdict --case FILE --phase baseline|fix --output FILE\n"
          "  plan    [--root evals/history] [--agent-bin agentastic]\n", stderr);
}

int main(int argc, char **argv) {
    if (argc < 2) { usage(); return 2; }
    init_families();
    const char *cmd = argv[1];
    const char *root = "evals/history";
    const char *logdir = getenv("HERMES_LOG_DIR");
    const char *agent_bin = "agentastic";
    const char *case_path = NULL, *phase = NULL, *out_path = NULL;
    int limit = 0;

    for (int i = 2; i < argc; i++) {
        if (strcmp(argv[i], "--root") == 0 && i + 1 < argc) root = argv[++i];
        else if (strcmp(argv[i], "--dir") == 0 && i + 1 < argc) logdir = argv[++i];
        else if (strcmp(argv[i], "--limit") == 0 && i + 1 < argc) limit = atoi(argv[++i]);
        else if (strcmp(argv[i], "--case") == 0 && i + 1 < argc) case_path = argv[++i];
        else if (strcmp(argv[i], "--phase") == 0 && i + 1 < argc) phase = argv[++i];
        else if (strcmp(argv[i], "--output") == 0 && i + 1 < argc) out_path = argv[++i];
        else if (strcmp(argv[i], "--agent-bin") == 0 && i + 1 < argc) agent_bin = argv[++i];
        else { fprintf(stderr, "hist_evals: unknown option %s\n", argv[i]); usage(); return 2; }
    }

    if (strcmp(cmd, "mine") == 0) {
        if (!logdir || !*logdir) { fputs("hist_evals mine: --dir required\n", stderr); return 2; }
        return mine_dir(logdir, 1);
    }
    if (strcmp(cmd, "list") == 0) return cmd_list(root);
    if (strcmp(cmd, "check") == 0) return cmd_check(root, logdir, limit);
    if (strcmp(cmd, "verdict") == 0) {
        if (!case_path || !phase || !out_path) { usage(); return 2; }
        return cmd_verdict(case_path, phase, out_path);
    }
    if (strcmp(cmd, "plan") == 0) return cmd_plan(root, agent_bin);
    fprintf(stderr, "hist_evals: unknown command %s\n", cmd);
    usage();
    return 2;
}
