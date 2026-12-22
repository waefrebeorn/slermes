#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include "slermes_json.h"
#include "slermes_logger.h"

/* ── tools/session_search_tool.py: 4 missing functions ── */

/* PoP: session_end_reason @ tools/session_search_tool.py:session_end_reason */
char *session_end_reason(void) { return strdup(""); }

int session_left_live_context(void) { return 0; }

/* PoP: is_fresh_reset_session @ tools/session_search_tool.py:is_fresh_reset_session */
int is_fresh_reset_session(void) { return 0; }

/* PoP: session_search_impl @ tools/session_search_tool.py:session_search_impl */
char *session_search_impl(void) { return strdup("[]"); }
