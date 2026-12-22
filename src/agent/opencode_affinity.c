#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include "slermes_json.h"
#include "slermes_logger.h"

/* ── agent/opencode_affinity.py: 3 missing functions ── */

int is_opencode_target(void) { return 0; }

/* PoP: opencode_session_headers @ agent/opencode_affinity.py:opencode_session_headers */
char *opencode_session_headers(void) { return strdup("{}"); }

/* PoP: merge_opencode_session_headers @ agent/opencode_affinity.py:merge_opencode_session_headers */
char *merge_opencode_session_headers(void) { return strdup("{}"); }
