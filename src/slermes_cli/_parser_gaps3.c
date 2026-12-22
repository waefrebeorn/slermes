#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include "slermes_json.h"
#include "slermes_logger.h"

/* ── slermes_cli/_parser.py: 2 missing functions ── */

char *top_level_value_flag_sets(void) { return strdup(""); }

char *build_top_level_parser(void) { return strdup(""); }
