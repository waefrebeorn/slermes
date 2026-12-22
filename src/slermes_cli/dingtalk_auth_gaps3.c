#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include "slermes_json.h"
#include "slermes_logger.h"

/* ── slermes_cli/dingtalk_auth.py: 2 missing functions ── */

/* PoP: begin_registration @ slermes_cli/dingtalk_auth.py:begin_registration */
char *begin_registration(void) { return strdup(""); }

/* PoP: poll_registration @ slermes_cli/dingtalk_auth.py:poll_registration */
char *poll_registration(void) { return strdup(""); }
