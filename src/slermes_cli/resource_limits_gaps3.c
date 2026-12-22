#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include "slermes_json.h"
#include "slermes_logger.h"

/* ── slermes_cli/resource_limits.py: 2 missing functions ── */


/* PoP: apply_nofile_soft_limit @ slermes_cli/resource_limits.py:apply_nofile_soft_limit */
char *apply_nofile_soft_limit(void) { return strdup(""); }

/* PoP: rlim_nofile_json @ slermes_cli/resource_limits.py:configured_nofile_soft_limit */
/* fx = {"config": {...}} -> int render or "null" */
char *rlim_nofile_json(const json_t *fx) {
    const json_t *cfg = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "config") : NULL;
    if (!cfg || cfg->type != JSON_OBJECT) return strdup("null");
    const json_t *runtime = json_obj_get(cfg, "runtime");
    if (!runtime) return strdup("4096");
    if (runtime->type != JSON_OBJECT) return strdup("null");
    const json_t *raw = json_obj_get(runtime, "nofile_soft_limit");
    if (!raw) return strdup("4096");
    if (raw->type == JSON_BOOL || raw->type != JSON_NUMBER) return strdup("null");
    if (raw->num_val != (double)(long long)raw->num_val) return strdup("null");
    long v = (long)raw->num_val;
    if (v <= 0) return strdup("null");
    char tmp[64];
    snprintf(tmp, sizeof(tmp), "%ld", v);
    return strdup(tmp);
}
