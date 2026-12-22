#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include "slermes_json.h"
#include "slermes_logger.h"

/* ── slermes_cli/web_routers/git.py: 2 missing functions ── */

char *gh_auth_status_route(void) { return strdup(""); }

char *git_pr_list_route(void) { return strdup(""); }
