#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include "slermes_json.h"
#include "slermes_logger.h"

/* ── slermes_cli/local_runtime/endpoint.py: 4 missing functions ── */

/* PoP: state_endpoint @ slermes_cli/local_runtime/endpoint.py:_state_endpoint */
char *state_endpoint(void) { return strdup(""); }

/* PoP: resolve_llamacpp_endpoint @ slermes_cli/local_runtime/endpoint.py:resolve_llamacpp_endpoint */
char *resolve_llamacpp_endpoint(void) { return strdup(""); }


int boot_in_flight(void) { return 0; }
