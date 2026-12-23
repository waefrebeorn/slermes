/*
 * swarm.c - run many coding tasks in parallel, each in its own git worktree,
 * under one manager that prints a single PASS/FAIL verdict.
 *
 * Model (Agentastic-style): one repo, many worktrees; each task gets an
 * isolated checkout so agents cannot overwrite each other; bounded
 * concurrency (worker pool); the manager waits for all and reports one summary.
 *
 * Usage:
 *   swarm <tasks-file> [--base <repo>] [--max N] [--delay MS]
 *
 * tasks-file: "name<TAB>command" per line ('#' = comment, blank = skip).
 * The command runs with the worktree as its working directory.
 * Exit 0 iff every task ran and exited 0; 1 if any task failed or did not run;
 * 2 on usage/IO errors.
 *
 * If git is not on PATH the tool says so and runs tasks in flat directories
 * (no isolation) instead of refusing to run. If git exists but <base> is not a
 * git repository it exits 2 rather than silently running in the main checkout.
 *
 * Standalone C11 + pthreads tool (no repo build changes).
 * Build: gcc -O2 -Wall -Wextra -o swarm.exe swarm.c -pthread
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <limits.h>
#include <pthread.h>
#include <windows.h>   /* Sleep */

#define SWARM_MAX_TASKS 4096
#define SWARM_PATH      1024
#define SWARM_CMD       4096
#define SWARM_NAME      256
#define SWARM_SLUG      96
#define SWARM_BRANCH    (SWARM_SLUG + 64)
#define SWARM_LINE      16384
#define SWARM_CMDLINE   16384
#define SWARM_MAX_PAR   64

#ifdef _WIN32
#define SWARM_QUIET     " >NUL 2>&1"
#define SWARM_RM_DIR    "rmdir /s /q "
#endif

typedef struct {
    char name[SWARM_NAME];
    char slug[SWARM_SLUG];
    char worktree[SWARM_PATH * 2];
    char command[SWARM_CMD];
    int  status;   /* 0 ok, >0 child exit code, -1 not run / spawn error */
    int  started;
} task_t;

static task_t g_tasks[SWARM_MAX_TASKS];
static int g_n = 0;
static int g_max = 4;
static int g_delay_ms = 0;
static int g_next = 0;
static int g_done = 0;
static int g_degraded = 0;   /* tasks not running in a real worktree */

static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t  g_cv = PTHREAD_COND_INITIALIZER;

static void trim(char *s) {
    size_t n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1])) s[--n] = '\0';
    char *p = s;
    while (*p && isspace((unsigned char)*p)) p++;
    if (p != s) memmove(s, p, strlen(p) + 1);
}

/* Bounded copy. Returns 0 on success, -1 if dst is too small (truncates). */
static int copy_str(char *dst, size_t dstsz, const char *src) {
    size_t n = strlen(src);
    size_t keep;
    if (dstsz == 0) return -1;
    keep = (n < dstsz) ? n : dstsz - 1;
    memcpy(dst, src, keep);
    dst[keep] = '\0';
    return (keep == n) ? 0 : -1;
}

/* Filesystem-safe slug: alnum, '-' and '_'; everything else becomes '_'.
 * The task index is also part of the worktree/branch name, so two tasks that
 * slugify the same still get distinct directories and branches. */
static void slugify(const char *name, char *out, size_t outsz) {
    size_t i = 0;
    if (outsz == 0) return;
    out[0] = '\0';
    for (const char *p = name; *p != '\0' && i + 1 < outsz; p++) {
        unsigned char c = (unsigned char)*p;
        char rep;
        if (isalnum(c)) rep = (char)c;
        else if (c == '-' || c == '_') rep = (char)c;
        else rep = '_';   /* '.', '/', ':', quotes, spaces, ... */
        out[i++] = rep;
    }
    while (i > 0 && out[i - 1] == '_') i--;
    out[i] = '\0';
    if (i == 0) copy_str(out, outsz, "task");
}

/* Build "<base>/.swarm/wt-<index>-<slug>". 0 ok, -1 if it would not fit. */
static int build_worktree(char *out, size_t outsz, const char *base,
                          int idx, const char *slug) {
    char basebuf[SWARM_PATH];
    int n;
    if (copy_str(basebuf, sizeof basebuf, (base && *base) ? base : ".") != 0)
        return -1;
    n = snprintf(out, outsz, "%s/.swarm/wt-%d-%s", basebuf, idx, slug);
    return (n >= 0 && (size_t)n < outsz) ? 0 : -1;
}

/* Run a command line through cmd.exe; return its exit code, or -1 if the
 * command could not be launched at all.
 *
 * mingw-w64's system() returns the child's exit code directly (verified:
 * exit 7 -> 7, exit 300 -> 300, false -> 1), unlike POSIX where it returns a
 * wait status and would need WEXITSTATUS(). Returning a non-zero code here
 * matters: the old version collapsed every non-zero status to -1, so a task
 * exiting 7 was reported as "spawn error" instead of exit 7. */
static int run_wait(const char *cmdline) {
    int rc = system(cmdline);
    if (rc == -1) return -1;
    return rc;
}

static int ensure_dir(const char *path) {
    char cmd[SWARM_CMDLINE];
    int n = snprintf(cmd, sizeof cmd,
                     "if not exist \"%s\" mkdir \"%s\"" SWARM_QUIET, path, path);
    if (n < 0 || (size_t)n >= sizeof cmd) return -1;
    return run_wait(cmd);
}

/* Create (or recreate) the per-task worktree. Returns 1 for a real worktree,
 * 0 when the task must fall back to a flat directory (reported as degraded). */
static int prepare_worktree(task_t *t, int idx, const char *base) {
    char cmd[SWARM_CMDLINE];
    char branch[SWARM_BRANCH];
    int rc;

    /* Recreate from scratch: a stale worktree, branch or directory from an
     * earlier run would otherwise make `git worktree add` fail, and the tool
     * would quietly fall back to the main checkout. */
    snprintf(cmd, sizeof cmd,
             "git -C \"%s\" worktree remove --force \"%s\"" SWARM_QUIET,
             base, t->worktree);
    run_wait(cmd);
    snprintf(cmd, sizeof cmd, SWARM_RM_DIR "\"%s\"" SWARM_QUIET, t->worktree);
    run_wait(cmd);
    snprintf(cmd, sizeof cmd,
             "git -C \"%s\" worktree prune" SWARM_QUIET, base);
    run_wait(cmd);

    snprintf(branch, sizeof branch, "swarm/%d-%s", idx, t->slug);
    snprintf(cmd, sizeof cmd,
             "git -C \"%s\" branch -D \"%s\"" SWARM_QUIET, base, branch);
    run_wait(cmd);

    snprintf(cmd, sizeof cmd,
             "git -C \"%s\" worktree add --force \"%s\" -b \"%s\" HEAD",
             base, t->worktree, branch);
    rc = run_wait(cmd);
    if (rc == 0) return 1;

    fprintf(stderr, "swarm: warn: git worktree add failed for '%s' (exit %d); "
                    "running it in a flat directory\n", t->name, rc);
    g_degraded++;
    if (ensure_dir(t->worktree) != 0)
        fprintf(stderr, "swarm: error: cannot create '%s'\n", t->worktree);
    return 0;
}

static int git_available(void) {
    return run_wait("git --version" SWARM_QUIET) == 0;
}

static int git_is_repo(const char *base) {
    char cmd[SWARM_CMDLINE];
    int n = snprintf(cmd, sizeof cmd,
                     "git -C \"%s\" rev-parse --git-dir" SWARM_QUIET, base);
    if (n < 0 || (size_t)n >= sizeof cmd) return 0;
    return run_wait(cmd) == 0;
}

static int parse_int(const char *s, int *out) {
    char *end = NULL;
    long v;
    if (s == NULL || *s == '\0') return -1;
    v = strtol(s, &end, 10);
    if (end == s || *end != '\0') return -1;
    if (v < INT_MIN || v > INT_MAX) return -1;
    *out = (int)v;
    return 0;
}

/* Returns 0 ok, -1 open/IO error, -2 malformed input (caller exits 2). */
static int load_tasks(const char *path) {
    FILE *f = fopen(path, "r");
    char line[SWARM_LINE];
    int lineno = 0;

    if (f == NULL) {
        perror("open tasks");
        return -1;
    }
    while (fgets(line, sizeof line, f) != NULL) {
        char *tab, *name, *cmd;

        lineno++;
        if (!strchr(line, '\n') && !feof(f)) {
            int extra = fgetc(f);
            if (extra != EOF) {
                fprintf(stderr, "swarm: error: line %d is longer than %d bytes\n",
                        lineno, SWARM_LINE - 1);
                fclose(f);
                return -2;
            }
        }
        trim(line);
        if (line[0] == '\0' || line[0] == '#') continue;

        tab = strchr(line, '\t');
        if (tab == NULL) {
            fprintf(stderr, "swarm: warning: line %d has no TAB; skipped\n", lineno);
            continue;
        }
        *tab = '\0';
        name = line;
        cmd = tab + 1;
        trim(name);
        trim(cmd);
        if (name[0] == '\0' || cmd[0] == '\0') {
            fprintf(stderr, "swarm: warning: line %d has an empty name or command; skipped\n",
                    lineno);
            continue;
        }
        if (g_n >= SWARM_MAX_TASKS) {
            fprintf(stderr, "swarm: error: too many tasks (max %d)\n", SWARM_MAX_TASKS);
            fclose(f);
            return -2;
        }
        if (strlen(name) >= sizeof g_tasks[g_n].name ||
            strlen(cmd) >= sizeof g_tasks[g_n].command) {
            fprintf(stderr, "swarm: error: line %d name or command too long\n", lineno);
            fclose(f);
            return -2;
        }
        copy_str(g_tasks[g_n].name, sizeof g_tasks[g_n].name, name);
        if (copy_str(g_tasks[g_n].command, sizeof g_tasks[g_n].command, cmd) != 0) {
            fprintf(stderr, "swarm: error: line %d command too long\n", lineno);
            fclose(f);
            return -2;
        }
        slugify(name, g_tasks[g_n].slug, sizeof g_tasks[g_n].slug);
        g_tasks[g_n].status = -1;   /* not run yet */
        g_tasks[g_n].started = 0;
        g_n++;
    }
    if (ferror(f)) {
        fprintf(stderr, "swarm: error: read failed on '%s'\n", path);
        fclose(f);
        return -1;
    }
    fclose(f);
    if (g_n == 0) {
        fprintf(stderr, "swarm: no tasks\n");
        return -2;
    }
    return 0;
}

static void *worker(void *arg) {
    (void)arg;
    for (;;) {
        int idx;
        task_t *t;
        char cmd[SWARM_CMDLINE];
        int n, rc;

        pthread_mutex_lock(&g_lock);
        /* Exit only when every task has been taken *and* finished; otherwise a
         * worker could leave while peers are still running. */
        while (g_next >= g_n && g_done < g_n)
            pthread_cond_wait(&g_cv, &g_lock);
        if (g_next >= g_n && g_done >= g_n) {
            pthread_mutex_unlock(&g_lock);
            break;
        }
        idx = g_next++;
        pthread_mutex_unlock(&g_lock);

        t = &g_tasks[idx];
        if (g_delay_ms > 0) Sleep((DWORD)g_delay_ms);
        n = snprintf(cmd, sizeof cmd, "cd /d \"%s\" && %s", t->worktree, t->command);
        rc = (n > 0 && (size_t)n < sizeof cmd) ? run_wait(cmd) : -1;

        fflush(stdout);
        pthread_mutex_lock(&g_lock);
        t->status = rc;
        t->started = 1;
        g_done++;
        pthread_cond_broadcast(&g_cv);
        pthread_mutex_unlock(&g_lock);
    }
    return NULL;
}

int main(int argc, char **argv) {
    const char *tasks_path = NULL, *base_arg = NULL;
    char basebuf[SWARM_PATH];
    int max_parallel = 4;
    int have_git, i, nworkers, failed = 0, lr;
    pthread_t thr[SWARM_MAX_PAR];

    for (i = 1; i < argc; i++) {
        const char *a = argv[i];
        if (strcmp(a, "--base") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "swarm: --base requires a value\n");
                return 2;
            }
            base_arg = argv[++i];
        } else if (strcmp(a, "--max") == 0) {
            int v;
            if (i + 1 >= argc || parse_int(argv[i + 1], &v) != 0) {
                fprintf(stderr, "swarm: --max requires an integer\n");
                return 2;
            }
            i++;
            if (v < 1) v = 1;
            if (v > SWARM_MAX_PAR) v = SWARM_MAX_PAR;
            max_parallel = v;
        } else if (strcmp(a, "--delay") == 0) {
            int v;
            if (i + 1 >= argc || parse_int(argv[i + 1], &v) != 0) {
                fprintf(stderr, "swarm: --delay requires an integer (ms)\n");
                return 2;
            }
            i++;
            if (v < 0) v = 0;
            g_delay_ms = v;
        } else if (a[0] == '-' && a[1] != '\0') {
            fprintf(stderr, "swarm: unknown option '%s'\n", a);
            return 2;
        } else {
            tasks_path = a;
        }
    }
    if (tasks_path == NULL) {
        fprintf(stderr,
                "usage: swarm <tasks-file> [--base <repo>] [--max N] [--delay MS]\n");
        return 2;
    }
    if (copy_str(basebuf, sizeof basebuf, (base_arg && *base_arg) ? base_arg : ".") != 0) {
        fprintf(stderr, "swarm: error: --base path too long\n");
        return 2;
    }
    g_max = max_parallel;

    lr = load_tasks(tasks_path);
    if (lr != 0) return 2;

    for (i = 0; i < g_n; i++) {
        if (build_worktree(g_tasks[i].worktree, sizeof g_tasks[i].worktree,
                           basebuf, i, g_tasks[i].slug) != 0) {
            fprintf(stderr, "swarm: error: worktree path too long for task '%s'\n",
                    g_tasks[i].name);
            return 2;
        }
    }

    printf("swarm: %d task(s), max parallelism %d, base %s\n",
           g_n, g_max, basebuf);
    fflush(stdout);

    have_git = git_available();
    if (!have_git) {
        fprintf(stderr,
                "swarm: warning: git not found on PATH; tasks will run in flat "
                "directories under %s/.swarm (no isolation)\n", basebuf);
    } else if (!git_is_repo(basebuf)) {
        fprintf(stderr, "swarm: error: '%s' is not a git repository\n", basebuf);
        return 2;
    }

    /* 1. one worktree per task (sequential, recreated so re-runs are clean).
     * git needs the .swarm parent to exist before it can create a worktree. */
    if (have_git) {
        char swarmdir[SWARM_PATH * 2] = "";
        int n = snprintf(swarmdir, sizeof swarmdir, "%s/.swarm", basebuf);
        if (n < 0 || (size_t)n >= sizeof swarmdir ||
            ensure_dir(swarmdir) != 0) {
            fprintf(stderr, "swarm: error: cannot create worktree parent under '%s'\n",
                    basebuf);
            return 2;
        }
    }
    for (i = 0; i < g_n; i++) {
        if (have_git) {
            if (prepare_worktree(&g_tasks[i], i, basebuf) != 1)
                continue;   /* warning printed, running flat */
        } else {
            g_degraded++;
            if (ensure_dir(g_tasks[i].worktree) != 0)
                fprintf(stderr, "swarm: warn: cannot create '%s'\n",
                        g_tasks[i].worktree);
        }
    }

    /* 2. bounded-parallel worker pool */
    nworkers = g_max;
    for (i = 0; i < nworkers; i++) {
        if (pthread_create(&thr[i], NULL, worker, NULL) != 0) {
            fprintf(stderr, "swarm: warn: cannot start worker %d\n", i);
            nworkers = i;
            break;
        }
    }
    for (i = 0; i < nworkers; i++) pthread_join(thr[i], NULL);

    /* 3. manager verdict */
    for (i = 0; i < g_n; i++) {
        int ok = (g_tasks[i].started && g_tasks[i].status == 0);
        if (!ok) failed++;
    }
    printf("\n=== swarm manager: %d task(s), max parallelism %d ===\n", g_n, g_max);
    for (i = 0; i < g_n; i++) {
        int ok = (g_tasks[i].started && g_tasks[i].status == 0);
        printf("  [%s] %-24s exit=%d  %s\n", ok ? "PASS" : "FAIL",
               g_tasks[i].name, g_tasks[i].status, g_tasks[i].worktree);
    }
    if (g_degraded > 0)
        printf("note: %d task(s) ran without git isolation (flat directory)\n",
               g_degraded);
    printf("=== %s: %d passed, %d failed ===\n",
           failed ? "FAIL" : "PASS", g_n - failed, failed);
    return failed ? 1 : 0;
}