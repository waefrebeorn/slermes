#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include "slermes_json.h"
#include "slermes_logger.h"

/* ── slermes_cli/skin_engine.py: 2 missing functions ── */

char *list_skins(void) { return strdup(""); }

char *set_active_skin(void) { return strdup(""); }
