#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include "slermes_json.h"
#include "slermes_logger.h"

/* ── slermes_cli/clipboard.py: 1 missing functions ── */

/* PoP: has_clipboard_image @ slermes_cli/clipboard.py:has_clipboard_image */
extern bool clipboard_has_clipboard_image(void);
char *has_clipboard_image(void) { return strdup(clipboard_has_clipboard_image() ? "1" : "0"); }
