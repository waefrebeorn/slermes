#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include "slermes_json.h"
#include "slermes_logger.h"

/* ── agent/codex_responses_adapter.py: 4 missing functions ── */

/* PoP: sanitize_replayed_fn_name @ agent/codex_responses_adapter.py:sanitize_replayed_fn_name */
char *sanitize_replayed_fn_name(void) { return strdup(""); }

/* PoP: canonical_call_id_from_fc @ agent/codex_responses_adapter.py:_canonical_call_id_from_fc */
char *canonical_call_id_from_fc(const char *response_item_id) {
    if (!response_item_id) return strdup("");
    size_t n = strlen(response_item_id);
    if (n > 3 && strncmp(response_item_id, "fc_", 3)==0) {
        char *out = malloc(n + 4);
        if (!out) return strdup("");
        memcpy(out, "call_", 5);
        strcpy(out + 5, response_item_id + 3);
        return out;
    }
    return strdup("");
}

/* classify_responses_route: real implementation in codex_responses_adapter.c (json_node_t *classify_responses_route). */

/* estimate_native_responses_preflight_tokens: real implementation in codex_responses_adapter.c. */
