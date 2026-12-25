/* toolcall_audit.c -- C11 audit of agent tool-call latency from Hermes/Slermes logs.
 *
 * Answers, in one pass over agent.log*:
 *   - how much wall time tool calls waited (total, per tool, mean, max)
 *   - how much of that wait is the long tail (>10s, >60s)
 *   - which tool calls were the slowest
 *   - API-call latency, for comparison with tool wait
 *
 * Why C11: the audit used ad-hoc `rg | sed | awk` pipelines that re-read every
 * log for every question. One process reads all logs once; the same question is
 * answered in milliseconds instead of seconds, and the output is stable enough
 * to diff between runs.
 *
 * Build: gcc -std=c11 -O2 -Wall -Wextra -Werror tools/toolcall_audit.c -o .testbin/toolcall_audit.exe
 * Use:   ./.testbin/toolcall_audit.exe [--top N] [--json] [--dir LOGDIR] [LOGFILE...]
 * Env:   SLERMES_TOOLCALL_LOG_DIR (overrides directory discovery)
 * Exit:  0 on success, 2 on usage or I/O error
 */
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <dirent.h>
#include <sys/stat.h>
#endif

#define NAMELEN 96
#define PATHLEN 2048
#define MAXFILES 64

typedef struct {
    char name[NAMELEN];
    long calls;
    double total;
    double max;
    long n10;
    double over10;
    long n60;
    double over60;
} tool_stat_t;

typedef struct {
    double secs;
    char name[NAMELEN];
    char file[PATHLEN];
    long line;
} slow_call_t;

static tool_stat_t *g_tools;
static size_t g_ntools, g_ctools;
static slow_call_t *g_slow;
static size_t g_nslow, g_cslow;
static long g_total_calls;
static double g_total_secs;
static long g_api_calls;
static double g_api_secs;
static double g_api_max;

static void oom(void) {
    fputs("toolcall_audit: out of memory\n", stderr);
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
    if (n > 0 && (dir[n - 1] == '/' || dir[n - 1] == '\\')) {
        snprintf(out, osz, "%s%s", dir, name);
    } else {
        snprintf(out, osz, "%s%c%s", dir, sep, name);
    }
}

static tool_stat_t *tool_stat(const char *name) {
    for (size_t i = 0; i < g_ntools; i++)
        if (strcmp(g_tools[i].name, name) == 0) return &g_tools[i];
    if (g_ntools == g_ctools) {
        g_ctools = g_ctools ? g_ctools * 2 : 32;
        g_tools = (tool_stat_t *)realloc(g_tools, g_ctools * sizeof(*g_tools));
        if (!g_tools) oom();
    }
    tool_stat_t *t = &g_tools[g_ntools++];
    memset(t, 0, sizeof(*t));
    snprintf(t->name, sizeof(t->name), "%s", name);
    return t;
}

static void record_tool(const char *name, double secs, const char *file, long line) {
    tool_stat_t *t = tool_stat(name);
    t->calls++;
    t->total += secs;
    if (secs > t->max) t->max = secs;
    if (secs > 10.0) { t->n10++; t->over10 += secs; }
    if (secs > 60.0) { t->n60++; t->over60 += secs; }
    g_total_calls++;
    g_total_secs += secs;

    if (g_nslow == g_cslow) {
        g_cslow = g_cslow ? g_cslow * 2 : 256;
        g_slow = (slow_call_t *)realloc(g_slow, g_cslow * sizeof(*g_slow));
        if (!g_slow) oom();
    }
    slow_call_t *s = &g_slow[g_nslow++];
    s->secs = secs;
    snprintf(s->name, sizeof(s->name), "%s", name);
    snprintf(s->file, sizeof(s->file), "%s", file);
    s->line = line;
}

static void record_api(double secs) {
    g_api_calls++;
    g_api_secs += secs;
    if (secs > g_api_max) g_api_max = secs;
}

static void parse_line(const char *line, const char *file, long lineno) {
    const char *p = strstr(line, "agent.tool_executor: tool ");
    const char *marker = "agent.tool_executor: tool ";
    if (!p) {
        marker = ": tool ";
        p = strstr(line, marker);
    }
    if (p) {
        p += strlen(marker);
        const char *name_end = strchr(p, ' ');
        if (name_end) {
            size_t nl = (size_t)(name_end - p);
            const char *cp = strstr(name_end, " completed (");
            if (cp && nl > 0 && nl < NAMELEN) {
                const char *num = cp + strlen(" completed (");
                char *end = NULL;
                double secs = strtod(num, &end);
                if (end != num && end && *end == 's') {
                    char name[NAMELEN];
                    memcpy(name, p, nl);
                    name[nl] = '\0';
                    record_tool(name, secs, file, lineno);
                }
            }
        }
    }

    const char *api = strstr(line, "API call #");
    if (api) {
        const char *lat = strstr(api, "latency=");
        if (lat) {
            const char *num = lat + strlen("latency=");
            char *end = NULL;
            double secs = strtod(num, &end);
            if (end != num && end && *end == 's') record_api(secs);
        }
    }
}

static int read_log(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    char *line = (char *)malloc(16384);
    if (!line) { fclose(f); oom(); }
    long lineno = 0;
    while (fgets(line, 16384, f)) {
        lineno++;
        parse_line(line, path, lineno);
    }
    free(line);
    fclose(f);
    return 1;
}

static int cmp_name(const void *a, const void *b) {
    const char *sa = *(const char *const *)a;
    const char *sb = *(const char *const *)b;
    return strcmp(sa, sb);
}

static size_t list_logs(const char *dir, char **out, size_t max) {
    size_t n = 0;
#ifdef _WIN32
    char pattern[PATHLEN];
    join_path(pattern, sizeof(pattern), dir, "agent.log*");
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(pattern, &fd);
    if (h == INVALID_HANDLE_VALUE) return 0;
    do {
        if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && n < max) {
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
        if (strncmp(e->d_name, "agent.log", 9) != 0) continue;
        char full[PATHLEN];
        join_path(full, sizeof(full), dir, e->d_name);
        if (file_exists(full)) out[n++] = xstrdup(full);
    }
    closedir(d);
#endif
    if (n > 1) qsort(out, n, sizeof(out[0]), cmp_name);
    return n;
}

static const char *find_log_dir(char *buf, size_t bsz) {
    const char *env = getenv("SLERMES_TOOLCALL_LOG_DIR");
    if (env && *env) return env;
    env = getenv("HERMES_LOG_DIR");
    if (env && *env) return env;

    static const char *cands[] = { "logs", ".", NULL };
    for (size_t i = 0; cands[i]; i++) {
        char probe[PATHLEN];
        join_path(probe, sizeof(probe), cands[i], "agent.log");
        if (file_exists(probe)) return cands[i];
    }
    const char *lad = getenv("LOCALAPPDATA");
    if (lad && *lad) {
        snprintf(buf, bsz, "%s/hermes/logs", lad);
        return buf;
    }
    const char *home = getenv("HOME");
    if (!home) home = getenv("USERPROFILE");
    if (home && *home) {
        snprintf(buf, bsz, "%s/.hermes/logs", home);
        return buf;
    }
    return NULL;
}

static int cmp_stat_total(const void *a, const void *b) {
    const tool_stat_t *ta = *(const tool_stat_t *const *)a;
    const tool_stat_t *tb = *(const tool_stat_t *const *)b;
    if (ta->total < tb->total) return 1;
    if (ta->total > tb->total) return -1;
    return strcmp(ta->name, tb->name);
}

static int cmp_slow(const void *a, const void *b) {
    const slow_call_t *sa = (const slow_call_t *)a;
    const slow_call_t *sb = (const slow_call_t *)b;
    if (sa->secs < sb->secs) return 1;
    if (sa->secs > sb->secs) return -1;
    return 0;
}

static void json_escape(FILE *out, const char *s) {
    for (; *s; s++) {
        unsigned char c = (unsigned char)*s;
        if (c == '"' || c == '\\') { fputc('\\', out); fputc(c, out); }
        else if (c == '\n') fputs("\\n", out);
        else if (c == '\r') fputs("\\r", out);
        else if (c == '\t') fputs("\\t", out);
        else if (c < 0x20) fprintf(out, "\\u%04x", c);
        else fputc(c, out);
    }
}

static void print_json(size_t nfiles, size_t ntop) {
    printf("{\"files\":%zu,\"tool_calls\":%ld,\"tool_seconds\":%.2f,"
           "\"api_calls\":%ld,\"api_seconds\":%.2f,\"api_max_seconds\":%.2f,"
           "\"tools\":[",
           nfiles, g_total_calls, g_total_secs, g_api_calls, g_api_secs, g_api_max);
    for (size_t i = 0; i < g_ntools; i++) {
        tool_stat_t *t = &g_tools[i];
        printf("%s{\"name\":\"", i ? "," : "");
        json_escape(stdout, t->name);
        printf("\",\"calls\":%ld,\"total_seconds\":%.2f,\"mean_seconds\":%.2f,"
               "\"max_seconds\":%.2f,\"over_10s\":%ld,\"over_60s\":%ld}",
               t->calls, t->total, t->calls ? t->total / (double)t->calls : 0.0,
               t->max, t->n10, t->n60);
    }
    printf("],\"slowest\":[");
    if (g_nslow > 1) qsort(g_slow, g_nslow, sizeof(g_slow[0]), cmp_slow);
    size_t show = g_nslow < ntop ? g_nslow : ntop;
    for (size_t i = 0; i < show; i++) {
        slow_call_t *s = &g_slow[i];
        printf("%s{\"seconds\":%.2f,\"tool\":\"", i ? "," : "");
        json_escape(stdout, s->name);
        printf("\",\"file\":\"");
        json_escape(stdout, s->file);
        printf("\",\"line\":%ld}", s->line);
    }
    printf("]}\n");
}

static void usage(void) {
    fputs("usage: toolcall_audit [--top N] [--json] [--dir LOGDIR] [LOGFILE...]\n"
          "       Audit Hermes/Slermes agent logs for tool-call wait time.\n", stderr);
}

int main(int argc, char **argv) {
    size_t ntop = 15;
    int json = 0;
    const char *dir = NULL;
    char **files = (char **)calloc(MAXFILES, sizeof(char *));
    size_t nfiles = 0;
    if (!files) oom();

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--json") == 0) json = 1;
        else if (strcmp(argv[i], "--dir") == 0 && i + 1 < argc) dir = argv[++i];
        else if (strcmp(argv[i], "--top") == 0 && i + 1 < argc) {
            long v = strtol(argv[++i], NULL, 10);
            if (v > 0) ntop = (size_t)v;
        } else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            usage();
            return 0;
        } else if (argv[i][0] == '-') {
            fprintf(stderr, "toolcall_audit: unknown option %s\n", argv[i]);
            usage();
            return 2;
        } else if (nfiles < MAXFILES) {
            files[nfiles++] = argv[i];
        }
    }

    if (nfiles == 0) {
        if (!dir) {
            static char dirbuf[PATHLEN];
            dir = find_log_dir(dirbuf, sizeof(dirbuf));
        }
        if (!dir) {
            fputs("toolcall_audit: no log directory found (use --dir or SLERMES_TOOLCALL_LOG_DIR)\n", stderr);
            return 2;
        }
        nfiles = list_logs(dir, files, MAXFILES);
        if (nfiles == 0) {
            fprintf(stderr, "toolcall_audit: no agent.log* files in %s\n", dir);
            return 2;
        }
    }

    size_t read_ok = 0;
    for (size_t i = 0; i < nfiles; i++) {
        if (read_log(files[i])) read_ok++;
        else fprintf(stderr, "toolcall_audit: cannot open %s\n", files[i]);
    }
    if (read_ok == 0) return 2;

    if (json) {
        print_json(read_ok, ntop);
        return 0;
    }

    double total_wait = g_total_secs + g_api_secs;
    double api_share = total_wait > 0 ? 100.0 * g_api_secs / total_wait : 0.0;
    long n60 = 0;
    double over60 = 0.0;
    for (size_t i = 0; i < g_ntools; i++) { n60 += g_tools[i].n60; over60 += g_tools[i].over60; }

    printf("toolcall_audit: %zu log file(s), %ld tool calls, %.1fs (%.1fh) tool wait\n",
           read_ok, g_total_calls, g_total_secs, g_total_secs / 3600.0);
    printf("API: %ld calls, %.1fs (%.1fh), mean %.2fs, max %.2fs\n",
           g_api_calls, g_api_secs, g_api_secs / 3600.0,
           g_api_calls ? g_api_secs / (double)g_api_calls : 0.0, g_api_max);
    printf("wait mix: tools %.1f%% / api %.1f%%; >60s: %ld calls (%.1fs, %.1f%% of tool wait)\n\n",
           100.0 - api_share, api_share, n60, over60,
           g_total_secs > 0 ? 100.0 * over60 / g_total_secs : 0.0);

    tool_stat_t **order = (tool_stat_t **)calloc(g_ntools ? g_ntools : 1, sizeof(*order));
    if (!order) oom();
    for (size_t i = 0; i < g_ntools; i++) order[i] = &g_tools[i];
    if (g_ntools > 1) qsort(order, g_ntools, sizeof(*order), cmp_stat_total);

    printf("%-22s %8s %12s %9s %9s %7s %7s\n",
           "tool", "calls", "total_s", "mean_s", "max_s", ">10s", ">60s");
    for (size_t i = 0; i < g_ntools; i++) {
        tool_stat_t *t = order[i];
        printf("%-22s %8ld %12.1f %9.2f %9.2f %7ld %7ld\n",
               t->name, t->calls, t->total,
               t->calls ? t->total / (double)t->calls : 0.0, t->max, t->n10, t->n60);
    }

    printf("\nslowest calls:\n");
    if (g_nslow > 1) qsort(g_slow, g_nslow, sizeof(g_slow[0]), cmp_slow);
    size_t show = g_nslow < ntop ? g_nslow : ntop;
    for (size_t i = 0; i < show; i++) {
        slow_call_t *s = &g_slow[i];
        printf("%10.2fs  %-16s  %s:%ld\n", s->secs, s->name, s->file, s->line);
    }
    free(order);
    return 0;
}
