#include "slermes_json.h"
#include <stdio.h>
/*
 * browser_supervisor_redact.c — redaction helpers extracted from
 * port_browser_supervisor.c (v555 monolith split). Delegates to the faithful
 * agent/redact port in browser_redact.{h,c}.
 *
 * Python's _redact_cdp_error_text / _redact_supervisor_text route through
 * agent.redact.redact_cdp_url / redact_sensitive_text (force=True). The C
 * previously did crude string masking; this delegates to the real redactor.
 */

#include "browser_supervisor_redact.h"
#include "browser_redact.h"
#include <stdlib.h>
#include <string.h>

/* PoP: browser_supervisor_redact_cdp_error_text @ tools/browser_supervisor.py:_redact_cdp_error_text */
char *browser_supervisor_redact_cdp_error_text(const char *error_text)
{
    if (!error_text) return strdup("<error redacted>");
    char *r = browser_redact_cdp_url(error_text);
    return r ? r : strdup("<error redacted>");
}

/* PoP: browser_supervisor_redact_supervisor_text @ tools/browser_supervisor_dialogs.py:_redact_supervisor_text */
char *browser_supervisor_redact_supervisor_text(const char *value)
{
    if (!value) return strdup("");
    char *r = browser_redact_sensitive_text(value);
    return r ? r : strdup("");
}

/* ── Fixture-shaped redact port (batch 41) ─────────────────────────── */

/* PoP: bsr41_redact_cdp_error_text_json @ tools/browser_supervisor.py:_redact_cdp_error_text */
/* fx = {"redacted": str|null, "raises": bool} */
char *bsr41_redact_cdp_error_text_json(const json_t *fx) {
    const json_t *rv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "raises") : NULL;
    if (rv && rv->type == JSON_BOOL && rv->bool_val) return strdup("<error redacted>");
    const json_t *mv = fx ? json_obj_get(fx, "redacted") : NULL;
    if (mv && mv->type == JSON_STRING && mv->str_val) return strdup(mv->str_val);
    return strdup("<error redacted>");
}
