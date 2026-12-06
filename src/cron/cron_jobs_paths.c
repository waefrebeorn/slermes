/*
 * cron_jobs_paths.c - cron jobs directory / lock-file helpers.
 *
 * Split from port_cron_jobs.c (soul.md: self-contained modules). Path
 * construction plus the directory lock. No file-scope state.
 */
#include "cron_jobs_paths.h"
#include "cron_jobs.h"
#include "cron_jobs_time.h"
#include "hermes_strutil.h"
#include "hermes_fs.h"
#include "slermes_home.h"
#include "datetime.h"
#include "cron.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <stdbool.h>
#include <time.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/file.h>
#include <dirent.h>
#include <limits.h>
#include "uuid.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>

/* Home fallback when no home env is configured: <user home>/<dotdir>,
 * mirroring LIVE expanduser-based defaults (never a baked /tmp). The
 * returned pointer is to a static buffer: use it immediately. */
static const char *home_fallback_dir(const char *dotdir) {
    static char buf[1024];
    extern void hermes_user_home(char *, size_t);
    char uh[1024];
    hermes_user_home(uh, sizeof(uh));
    snprintf(buf, sizeof(buf), "%s/%s", uh, dotdir);
    return buf;
}



/* ── small utilities ──────────────────────────────────────────────── */ char *xstrdup(const char *s) {
    if (!s) return NULL;
    size_t n = strlen(s) + 1;
    char *p = malloc(n);
    if (p) memcpy(p, s, n);
    return p;
}
 char *set_err(char **err, const char *msg) {
    if (err) *err = xstrdup(msg);
    return NULL;
}


/* strip leading+trailing ASCII whitespace, return malloc'd copy */

/* in-place ASCII lowercase */

/* Join home + relpath into a malloc'd absolute path. */
static char *home_join(const char *relpath) {
    const char *home = slermes_home();
    if (!home) home = home_fallback_dir(".slermes");
    size_t n = strlen(home) + 1 + strlen(relpath) + 1;
    char *p = malloc(n);
    if (!p) return NULL;
    snprintf(p, n, "%s/%s", home, relpath);
    return p;
}


/* mkdir -p for a single path (parents assumed to exist or created by caller). */

/* ── Paths (PoP: module-level path helpers) ───────────────────────── */

/* PoP: cronjobs_cron_dir @ cron/jobs.py:CRON_DIR */
char *cronjobs_cron_dir(void) { return home_join("cron"); }


/* PoP: cronjobs_jobs_file @ cron/jobs.py:JOBS_FILE */
char *cronjobs_jobs_file(void) { return home_join("cron/jobs.json"); }


/* PoP: cronjobs_jobs_lock_file @ cron/jobs.py:_jobs_lock_file */
char *cronjobs_jobs_lock_file(void) { return home_join("cron/.jobs.lock"); }


/* PoP: cronjobs_output_dir @ cron/jobs.py:OUTPUT_DIR */
char *cronjobs_output_dir(void) { return home_join("cron/output"); }


/* PoP: cronjobs_ticker_heartbeat_file @ cron/jobs.py:TICKER_HEARTBEAT_FILE */
char *cronjobs_ticker_heartbeat_file(void) { return home_join("cron/ticker_heartbeat"); }


/* PoP: cronjobs_ticker_success_file @ cron/jobs.py:TICKER_SUCCESS_FILE */
char *cronjobs_ticker_success_file(void) { return home_join("cron/ticker_last_success"); }








/* PoP: cronjobs_ensure_dirs @ cron/jobs.py:ensure_dirs */
bool cronjobs_ensure_dirs(void) {
    char *cron = cronjobs_cron_dir();
    char *out = cronjobs_output_dir();
    bool ok = false;
    if (cron && out) {
        if (fs_mkdir_p(cron, 0700) == 0 && fs_mkdir_p(out, 0700) == 0) {
            cronjobs_secure_dir(cron);
            cronjobs_secure_dir(out);
            ok = true;
        }
    }
    free(cron);
    free(out);
    return ok;
}


/* ── Cross-process advisory lock (mirrors _jobs_lock) ─────────────── */
/* Returns an open fd holding LOCK_EX on <cron>/.jobs.lock, or -1 (degrade to
 * no-lock, matching the Python fall-open behaviour). Release with
 * cronjobs_unlock(). */ int cronjobs_lock(void) {
    cronjobs_ensure_dirs();
    char *lp = cronjobs_jobs_lock_file();
    if (!lp) return -1;
    int fd = open(lp, O_CREAT | O_RDWR, 0600);
    free(lp);
    if (fd < 0) return -1;
    if (flock(fd, LOCK_EX) != 0) {
        /* fall open: keep fd (still gives us a handle to close) */
    }
    return fd;
}
 void cronjobs_unlock(int fd) {
    if (fd >= 0) {
        flock(fd, LOCK_UN);
        close(fd);
    }
}
