/*
 * port_slermes_cli_migrate.c — C port of slermes_cli/migrate.py (select helpers)
 */

#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
extern void slermes_user_home(char *buf, size_t sz);
extern void slermes_temp_dir(char *buf, size_t sz);
static const char *slermes_home_fallback(void) { static char buf[1024]; slermes_user_home(buf, sizeof buf); return buf; }

/* Resolve the active SLERMES_HOME (mirrors slermes_cli.config.get_slermes_home):
 * $SLERMES_HOME if set, else ~/.slermes. Returns malloc'd string. */
static char *migrate_slermes_home(void) {
    const char *env = getenv("SLERMES_HOME");
    if (env && env[0]) return strdup(env);
    const char *home = getenv("HOME");
    if (!home || !home[0]) home = slermes_home_fallback();
    char *out = malloc(strlen(home) + 16);
    snprintf(out, strlen(home) + 16, "%s/.slermes", home);
    return out;
}

/* PoP: string @ slermes_cli/migrate.py:_resolve_config_path */
/* Best-effort: locate the active config.yaml on disk — <slermes_home>/config.yaml.
 * Returns a malloc'd path string (caller frees) or NULL on alloc failure. */
char *cli_slermes_cli_migrate__resolve_config_path(void) {
    char *home = migrate_slermes_home();
    if (!home) return NULL;
    size_t need = strlen(home) + strlen("/config.yaml") + 1;
    char *path = malloc(need);
    if (!path) { free(home); return NULL; }
    snprintf(path, need, "%s/config.yaml", home);
    free(home);
    return path;
}

