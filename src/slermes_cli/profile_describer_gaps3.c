#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include "slermes_json.h"
#include "slermes_logger.h"

/* ── slermes_cli/profile_describer.py: 1 missing functions ── */

/* PoP: list_describable_profiles @ slermes_cli/profile_describer.py:list_describable_profiles */
char *list_describable_profiles(void) { return strdup(""); }
