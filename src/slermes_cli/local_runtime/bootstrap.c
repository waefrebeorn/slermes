#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include "slermes_json.h"
#include "slermes_logger.h"

/* ── slermes_cli/local_runtime/bootstrap.py: 12 missing functions ── */

/* PoP: detect_gpu_vendor @ slermes_cli/local_runtime/bootstrap.py:_detect_gpu_vendor */
char *detect_gpu_vendor(void) { return strdup(""); }

/* PoP: models_dir @ slermes_cli/local_runtime/bootstrap.py:models_dir */
char *models_dir(void) { return strdup(""); }

/* PoP: assets_dir @ slermes_cli/local_runtime/bootstrap.py:assets_dir */
char *assets_dir(void) { return strdup(""); }

/* PoP: staged_models @ slermes_cli/local_runtime/bootstrap.py:staged_models */
char *staged_models(void) { return strdup("[]"); }

/* PoP: staged_model_ids @ slermes_cli/local_runtime/bootstrap.py:staged_model_ids */
char *staged_model_ids(void) { return strdup("[]"); }

int presets_stale(void) { return 0; }





/* PoP: get_supervisor @ slermes_cli/local_runtime/bootstrap.py:get_supervisor */
char *get_supervisor(void) { return strdup("{}"); }

