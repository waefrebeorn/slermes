/*
 * slermes_redact.h — Public API for the secret/token redaction engine.
 *
 * Slermes-owned header (renamed from slermes_redact.h in the identity
 * burn-down; the old header remains as a forwarder during the transition).
 * The redaction engine lives in src/plugins/platforms/bluebubbles/redact.c.
 */

#ifndef SLERMES_REDACT_H
#define SLERMES_REDACT_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Redact secrets/tokens/keys from arbitrary text. Caller frees result. */
char *slermes_redact(const char *input);
/* Like slermes_redact but preserves key:value patterns inside source code. */
char *slermes_redact_code_file(const char *input);
/* Force-redact regardless of the security.redact_secrets opt-out (used for
 * compaction summary persistence boundaries — see
 * context_compressor.py:_redact_compaction_text). Caller frees result. */
char *slermes_redact_force(const char *input);
/* Add a custom regex/string redaction pattern at runtime. */
bool slermes_redact_add_pattern(const char *pattern);
/* Clear all runtime-added patterns. */
void slermes_redact_clear_patterns(void);

#ifdef __cplusplus
}
#endif

#endif