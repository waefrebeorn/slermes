#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include "slermes_json.h"
#include "slermes_logger.h"

/* ── agent/process_bootstrap.py: 8 missing functions ── */

void *happy_eyeballs_create_connection(void) { return NULL; }

/* PoP: default_backend @ agent/process_bootstrap.py:_default_backend */
char *default_backend(void) { return strdup(""); }



/* PoP: shared_transport_cls @ agent/process_bootstrap.py:_shared_transport_cls */
char *shared_transport_cls(void) { return strdup(""); }

/* PoP: shared_transport_key @ agent/process_bootstrap.py:_shared_transport_key */
char *shared_transport_key(void) { return strdup(""); }

void *get_shared_transport(void) { return NULL; }

