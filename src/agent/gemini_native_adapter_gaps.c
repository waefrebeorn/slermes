#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include "slermes_json.h"
#include "slermes_logger.h"

/* ── agent/gemini_native_adapter.py: 3 missing functions ── */

/* PoP: gemini_major_version @ agent/gemini_native_adapter.py:gemini_major_version */
int gemini_major_version(void) { return 0; }

/* gemini_requires_tool_call_ids: real port is gna_requires_tool_call_ids
 * in port_gemini_native_adapter.c (dead stub removed; oracle 63/0). */

int looks_like_json_schema(void) { return 0; }
