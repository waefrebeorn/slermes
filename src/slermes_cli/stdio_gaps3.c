#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include "slermes_json.h"
#include "slermes_logger.h"

/* ── slermes_cli/stdio.py: 1 missing functions ── */

/* PoP: configure_windows_stdio @ slermes_cli/stdio.py:configure_windows_stdio */
char *configure_windows_stdio(void) { return strdup(""); }
