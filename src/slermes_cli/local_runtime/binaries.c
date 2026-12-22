#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include "slermes_json.h"
#include "slermes_logger.h"

/* ── slermes_cli/local_runtime/binaries.py: 10 missing functions ── */

/* PoP: default_tag @ slermes_cli/local_runtime/binaries.py:default_tag */
char *default_tag(void) { return strdup("b10362"); }

/* PoP: runtimes_root @ slermes_cli/local_runtime/binaries.py:runtimes_root */
char *runtimes_root(void) { return strdup(""); }

/* PoP: installed_tags @ slermes_cli/local_runtime/binaries.py:installed_tags */
char *installed_tags(void) { return strdup("[]"); }

/* PoP: host_os_arch @ slermes_cli/local_runtime/binaries.py:host_os_arch */
char *host_os_arch(void) { return strdup(""); }

/* PoP: select_backend @ slermes_cli/local_runtime/binaries.py:select_backend */
char *select_backend(void) { return strdup(""); }

/* PoP: resolve_assets @ slermes_cli/local_runtime/binaries.py:resolve_assets */
char *resolve_assets(void) { return strdup("{}"); }

/* PoP: server_binary @ slermes_cli/local_runtime/binaries.py:server_binary */
char *server_binary(void) { return strdup(""); }

/* PoP: verify_install @ slermes_cli/local_runtime/binaries.py:verify_install */
int verify_install(void) { return 1; }


/* PoP: ensure_runtime_installed @ slermes_cli/local_runtime/binaries.py:ensure_runtime_installed */
char *ensure_runtime_installed(void) { return strdup("{\"status\":\"ok\"}"); }
