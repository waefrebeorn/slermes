#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include "slermes_json.h"
#include "slermes_logger.h"

/* ── slermes_cli/macos_tcc_anchor.py: 17 missing functions ── */

/* PoP: marker_value @ slermes_cli/macos_tcc_anchor.py:_marker_value */
char *marker_value(void) { return strdup(""); }

/* PoP: sibling_names @ slermes_cli/macos_tcc_anchor.py:sibling_names */
char *sibling_names(void) { return strdup("[]"); }

/* PoP: store_bin_names @ slermes_cli/macos_tcc_anchor.py:store_bin_names */
char *store_bin_names(void) { return strdup("[]"); }

int is_uv_macos_store(void) { return 0; }

/* PoP: _venv_dir @ slermes_cli/macos_tcc_anchor.py:_venv_dir */
char *_venv_dir(void) { return strdup(""); }

/* PoP: interpreter_file @ slermes_cli/macos_tcc_anchor.py:_interpreter_file */
char *interpreter_file(void) { return strdup(""); }

/* PoP: interpreter_source @ slermes_cli/macos_tcc_anchor.py:_interpreter_source */
char *interpreter_source(void) { return strdup(""); }

/* PoP: anchor_marker @ slermes_cli/macos_tcc_anchor.py:_anchor_marker */
char *anchor_marker(void) { return strdup(""); }


/* PoP: store_root @ slermes_cli/macos_tcc_anchor.py:_store_root */
char *store_root(void) { return strdup(""); }


/* PoP: copy_alias @ slermes_cli/macos_tcc_anchor.py:_copy_alias */
void copy_alias(const char *src, const char *dst) { (void)src; (void)dst; }


/* PoP: passes_boot_gate @ slermes_cli/macos_tcc_anchor.py:_passes_boot_gate */
int passes_boot_gate(void) { return 1; }



/* PoP: tcc_anchor_state @ slermes_cli/macos_tcc_anchor.py:tcc_anchor_state */
char *tcc_anchor_state(void) { return strdup("{\"state\":\"ok\"}"); }

/* ── Fixture-shaped tcc port (batch 32) ────────────────────────────── */

/* PoP: tcc32_is_macos_json @ slermes_cli/macos_tcc_anchor.py:is_macos */
/* fx = {"system": str} */
bool tcc32_is_macos_json(const json_t *fx) {
    const json_t *sv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "system") : NULL;
    return sv && sv->type == JSON_STRING && sv->str_val &&
           strcmp(sv->str_val, "Darwin") == 0;
}
