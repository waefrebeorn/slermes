/*
 * port_tools_clarify_gateway.c — C port of tools/clarify_gateway.py
 *
 * Gateway-side clarify primitive: blocking event-based queue for the clarify tool.
 * The clarify tool asks the user a question and blocks the agent thread until
 * they respond. In gateway mode the agent runs on a worker thread while the
 * event loop handles the user's reply.
 *
 * State is module-level so platform adapters can call resolve_gateway_clarify
 * without holding a back-reference to the GatewayRunner instance.
 *
 * Two delivery paths from the adapter:
 *   1. Button UI — adapters override send_clarify to render inline buttons.
 *      The button callback resolves with the chosen string.
 *   2. Text fallback — adapters without rich UI render a numbered list.
 */

#include "slermes_logger.h"
#include "slermes_json.h"
#include "slermes_core_types.h"
#include "slermes_yaml.h"
#define _POSIX_C_SOURCE 200809L
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/*
 * Clarify entry structure — mirrors Python _ClarifyEntry dataclass.
 * In the C implementation, entries are managed via a simple linked list
 * since the full threading/event infrastructure is in the gateway layer.
 */
typedef struct clarify_entry {
    char clarify_id[128];
    char session_key[256];
    char question[1024];
    char choices[16][256];   /* up to 16 canned choices (for _coerce_text_response) */
    int  choice_count;
    int is_active;
    int awaiting_text;
    char response[1024];     /* resolved answer, kept for wait_for_response */
    struct clarify_entry *next;
} clarify_entry_t;

static clarify_entry_t *g_entries = NULL;
static int g_entry_count = 0;


/* Per-session notify callbacks — Python: _notify_cbs dict. */
typedef struct notify_cb {
    char session_key[256];
    void *cb;
    struct notify_cb *next;
} notify_cb_t;
static notify_cb_t *g_notify_cbs = NULL;

/* PoP: cli_tools_clarify_gateway_resolve_gateway_clarify @ agent/empty_response_guard.py:signature */

/* PoP: cli_tools_clarify_gateway_resolve_gateway_clarify @ tools/clarify_gateway.py:wait_for_response */

/* PoP: cli_tools_clarify_gateway_resolve_gateway_clarify @ tools/clarify_gateway.py:resolve_gateway_clarify */
int cli_tools_clarify_gateway_resolve_gateway_clarify(const char *clarify_id, const char *response) {
    /*
     * Unblock the agent thread waiting on clarify_id.
     * Returns 1 if an entry was found and resolved, 0 otherwise.
     */
    if (!clarify_id || !response) {
        slermes_log(LOG_WARNING, "clarify_gateway", "resolve: NULL clarify_id or response");
        return 0;
    }
    clarify_entry_t *cur = g_entries;
    while (cur) {
        if (strcmp(cur->clarify_id, clarify_id) == 0 && cur->is_active) {
            cur->is_active = 0;
            snprintf(cur->response, sizeof(cur->response), "%s", response);
            slermes_log(LOG_INFO, "clarify_gateway",
                       "resolve: clarified id=%.30s response=%.50s", clarify_id, response);
            return 1;
        }
        cur = cur->next;
    }
    slermes_log(LOG_DEBUG, "clarify_gateway", "resolve: no active entry for id=%.30s", clarify_id);
    return 0;
}

/* PoP: cli_tools_clarify_gateway_mark_awaiting_text @ tools/clarify_gateway.py:get_pending_for_session */
clarify_entry_t* cli_tools_clarify_gateway_get_pending_for_session(const char *session_key) {
    /*
     * Return the OLDEST pending clarify entry for a session, or NULL.
     * Used by the text-fallback intercept in _handle_message.
     */
    if (!session_key) return NULL;
    clarify_entry_t *cur = g_entries;
    while (cur) {
        if (cur->is_active && cur->awaiting_text && strcmp(cur->session_key, session_key) == 0) {
            slermes_log(LOG_DEBUG, "clarify_gateway",
                       "get_pending: found awaiting entry for session=%.40s", session_key);
            return cur;
        }
        cur = cur->next;
    }
    return NULL;
}

/* PoP: cli_tools_clarify_gateway_mark_awaiting_text @ tools/clarify_gateway.py:mark_awaiting_text */
int cli_tools_clarify_gateway_mark_awaiting_text(const char *clarify_id) {
    /*
     * Flip an entry into text-capture mode (user picked the 'Other' button).
     * Returns 1 if the entry exists and was flipped, 0 otherwise.
     */
    if (!clarify_id) return 0;
    clarify_entry_t *cur = g_entries;
    while (cur) {
        if (strcmp(cur->clarify_id, clarify_id) == 0 && cur->is_active) {
            cur->awaiting_text = 1;
            slermes_log(LOG_INFO, "clarify_gateway",
                       "mark_awaiting_text: id=%.30s now awaiting free-form text", clarify_id);
            return 1;
        }
        cur = cur->next;
    }
    slermes_log(LOG_DEBUG, "clarify_gateway",
               "mark_awaiting_text: no active entry for id=%.30s", clarify_id);
    return 0;
}

/* PoP: cli_tools_clarify_gateway_has_pending @ tools/clarify_gateway.py:has_pending */
int cli_tools_clarify_gateway_has_pending(const char *session_key) {
    /*
     * Return 1 when this session has at least one pending clarify entry.
     */
    if (!session_key) return 0;
    clarify_entry_t *cur = g_entries;
    while (cur) {
        if (cur->is_active && strcmp(cur->session_key, session_key) == 0) {
            return 1;
        }
        cur = cur->next;
    }
    return 0;
}

int tools_clarify_gateway_resolve_clarify_timeout(const char *config_json);

/* PoP: cli_tools_clarify_gateway_get_clarify_timeout @ tools/clarify_gateway.py:get_clarify_timeout */
int cli_tools_clarify_gateway_get_clarify_timeout(void) {
    /*
     * Read the clarify response timeout (seconds) from config.
     * Defaults to 600 (10 minutes) — long enough for the user to type a
     * thoughtful response, short enough that an abandoned prompt eventually
     * unblocks the agent thread instead of pinning the running-agent guard
     * forever. Reads agent.clarify_timeout from config.yaml.
     */
    /* Python: resolve_clarify_timeout(load_config()) with a 90 s default. This
     * returned a hardcoded 600 and never read config.yaml, so an unanswered
     * prompt held the agent thread ten minutes where Python frees it in 90 s. */
    slermes_config_t cfg;
    memset(&cfg, 0, sizeof cfg);
    if (!slermes_config_load(&cfg, NULL)) return 90;
    char *err = NULL;
    yaml_doc_t *doc = yaml_parse_file(cfg.config_path, &err);
    if (!doc) { free(err); return 90; }
    char *all = yaml_to_json_string(doc, NULL);
    yaml_free(doc);
    int timeout = tools_clarify_gateway_resolve_clarify_timeout(all ? all : "{}");
    free(all);
    slermes_log(LOG_DEBUG, "clarify_gateway", "get_clarify_timeout: %d seconds", timeout);
    return timeout;
}

/* PoP: cli_tools_clarify_gateway_register_notify @ tools/clarify_gateway.py:register_notify */
void cli_tools_clarify_gateway_register_notify(const char *session_key, void *callback) {
    /*
     * Register a per-session notify callback used by clarify_callback.
     * The callback bridges sync->async: runs on the agent thread and
     * schedules the adapter send_clarify call on the event loop.
     */
    if (!session_key || !callback) {
        slermes_log(LOG_WARNING, "clarify_gateway", "register_notify: NULL key or callback");
        return;
    }
    /* Mirrors Python's _notify_cbs dict: upsert per-session callback. */
    notify_cb_t *cur = g_notify_cbs;
    while (cur) {
        if (strcmp(cur->session_key, session_key) == 0) {
            cur->cb = callback;
            return;
        }
        cur = cur->next;
    }
    notify_cb_t *node = calloc(1, sizeof(*node));
    if (!node) return;
    snprintf(node->session_key, sizeof(node->session_key), "%s", session_key);
    node->cb = callback;
    node->next = g_notify_cbs;
    g_notify_cbs = node;
}

/* PoP: cli_tools_clarify_gateway_unregister_notify @ tools/clarify_gateway.py:unregister_notify */
void cli_tools_clarify_gateway_unregister_notify(const char *session_key) {
    /*
     * Drop the per-session notify callback and cancel any pending clarify entries.
     * Cancel any pending entries so blocked threads unwind when the run ends.
     */
    if (!session_key) return;
    /* Drop the per-session notify callback (Python: _notify_cbs.pop). */
    notify_cb_t **pp = &g_notify_cbs;
    while (*pp) {
        if (strcmp((*pp)->session_key, session_key) == 0) {
            notify_cb_t *dead = *pp;
            *pp = dead->next;
            free(dead);
            break;
        }
        pp = &(*pp)->next;
    }
    int cancelled = 0;
    clarify_entry_t *cur = g_entries;
    while (cur) {
        if (cur->is_active && strcmp(cur->session_key, session_key) == 0) {
            cur->is_active = 0;
            cancelled++;
        }
        cur = cur->next;
    }
    slermes_log(LOG_INFO, "clarify_gateway",
               "unregister_notify: session=%.40s cancelled=%d", session_key, cancelled);
}

/* PoP: cli_tools_clarify_gateway_get_notify @ tools/clarify_gateway.py:get_notify */
void *cli_tools_clarify_gateway_get_notify(const char *session_key) {
    /* Python: with _lock: return _notify_cbs.get(session_key) */
    if (!session_key) return NULL;
    notify_cb_t *cur = g_notify_cbs;
    while (cur) {
        if (strcmp(cur->session_key, session_key) == 0) return cur->cb;
        cur = cur->next;
    }
    return NULL;
}

/* ================================================================
 *  Text-response resolution (choice coercion)
 * ================================================================ */

/* PoP: cli_tools_clarify_gateway__coerce_text_response @ tools/clarify_gateway.py:_coerce_text_response */
/* Map typed choice replies to canonical choice text, otherwise keep custom text. */
/* PoP: cli_tools_clarify_gateway__coerce_text_response @ tools/computer_use/tool.py:_text_response */
char *cli_tools_clarify_gateway__coerce_text_response(const clarify_entry_t *entry, const char *response) {
    if (!response) return strdup("");
    /* strip */
    char text[2048];
    size_t n = 0;
    for (const char *p = response; *p && n + 1 < sizeof(text); p++) {
        if (!isspace((unsigned char)*p) || n > 0) text[n++] = *p;
    }
    while (n > 0 && isspace((unsigned char)text[n - 1])) n--;
    text[n] = '\0';
    if (entry && entry->choice_count > 0) {
        /* numeric index? */
        char *end = NULL;
        long idx = strtol(text, &end, 10);
        if (end != text && *end == '\0') {
            if (idx >= 1 && idx <= entry->choice_count)
                return strdup(entry->choices[idx - 1]);
        }
        /* exact casefold match */
        for (int i = 0; i < entry->choice_count; i++) {
            char a[256], b[256];
            size_t ia = 0, ib = 0;
            for (const char *p = text; *p; p++) a[ia++] = (char)tolower((unsigned char)*p); a[ia] = '\0';
            for (const char *p = entry->choices[i]; *p; p++) b[ib++] = (char)tolower((unsigned char)*p); b[ib] = '\0';
            /* strip trailing space on both */
            while (ia > 0 && isspace((unsigned char)a[ia - 1])) a[--ia] = '\0';
            while (ib > 0 && isspace((unsigned char)b[ib - 1])) b[--ib] = '\0';
            if (strcmp(a, b) == 0) return strdup(entry->choices[i]);
        }
    }
    return strdup(text);
}

/* PoP: commas @ tools/clarify_gateway.py:_coerce_multi_select_text */
/* Parse a typed multi-select reply into a JSON array of choice labels.
 * Accepts numbers and/or exact labels separated by commas (and, for
 * all-numeric replies, bare spaces): "1,3", "1 3", "staging, prod".
 * Returns NULL when any token is out of range or unrecognised (so the
 * caller can reject the reply cleanly). */
char *cli_tools_clarify_gateway__coerce_multi_select_text(const clarify_entry_t *entry, const char *text) {
    if (!text || !*text || !entry || entry->choice_count <= 0) return NULL;
    json_t *arr = json_array();
    if (!arr) return NULL;
    /* Collect tokens: split on commas; if no commas and every token is
     * numeric, also split on spaces. */
    char work[2048];
    size_t n = 0;
    for (const char *p = text; *p && n + 1 < sizeof(work); p++) {
        if (!isspace((unsigned char)*p) || n > 0) work[n++] = *p;
    }
    while (n > 0 && isspace((unsigned char)work[n - 1])) n--;
    work[n] = '\0';
    /* Determine tokens. */
    char *tokens[64];
    int ntok = 0;
    char *saveptr = NULL;
    int has_comma = strchr(work, ',') != NULL;
    if (has_comma) {
        char *tok = strtok_r(work, ",", &saveptr);
        while (tok && ntok < 64) {
            /* strip */
            char *s = tok; while (*s && isspace((unsigned char)*s)) s++;
            char *e = s + strlen(s); while (e > s && isspace((unsigned char)*(e-1))) e--;
            if (e > s) { tokens[ntok++] = strndup(s, (size_t)(e - s)); }
            tok = strtok_r(NULL, ",", &saveptr);
        }
    } else {
        char *save2 = NULL;
        char *tok = strtok_r(work, " \t", &save2);
        int allnum = 1;
        char *toks[64]; int nt2 = 0;
        while (tok && nt2 < 64) { toks[nt2++] = tok; if (!allnum || !*tok) allnum = 0; tok = strtok_r(NULL, " \t", &save2); }
        if (nt2 > 1 && allnum) {
            for (int i = 0; i < nt2; i++) tokens[ntok++] = strdup(toks[i]);
        } else {
            /* single token */
            if (nt2 > 0) tokens[ntok++] = strdup(toks[0]);
        }
    }
    /* Resolve each token */
    int ok = 1;
    for (int t = 0; t < ntok && ok; t++) {
        char *tok = tokens[t];
        /* numeric? */
        char *end = NULL;
        long idx = strtol(tok, &end, 10);
        if (end != tok && *end == '\0') {
            if (idx >= 1 && idx <= entry->choice_count) {
                json_array_append(arr, json_new_string(entry->choices[idx - 1]));
            } else {
                ok = 0; /* out-of-range number → reject */
            }
        } else {
            /* case-insensitive exact label match */
            int found = 0;
            for (int i = 0; i < entry->choice_count; i++) {
                if (strlen(tok) == strlen(entry->choices[i])) {
                    int same = 1;
                    for (const char *a = tok, *b = entry->choices[i]; *a; a++, b++) {
                        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) { same = 0; break; }
                    }
                    if (same) { json_array_append(arr, json_new_string(entry->choices[i])); found = 1; break; }
                }
            }
            if (!found) ok = 0;
        }
        free(tok);
    }
    if (!ok) { json_free(arr); return NULL; }
    char *out = json_dumps(arr, 0);
    json_free(arr);
    return out;
}

/* ── NOTE: cli_tools_clarify_gateway__coerce_multi_select_text ──────────── */
/* The canonical PoP-tagged impl lives above (line ~232, using libjson's
 * json_array_append + json_dumps). A duplicate pre-libjson definition that
 * manually built the JSON string was removed here to fix the redefinition
 * error introduced by the rebase merge. */

/* PoP: cli_tools_clarify_gateway_resolve_text_response_for_session @ tools/clarify_gateway.py:resolve_text_response_for_session */
int cli_tools_clarify_gateway_resolve_text_response_for_session(const char *session_key, const char *response) {
    clarify_entry_t *entry = cli_tools_clarify_gateway_get_pending_for_session(session_key);
    if (!entry) return 0;
    char *coerced = cli_tools_clarify_gateway__coerce_text_response(entry, response);
    int ok = cli_tools_clarify_gateway_resolve_gateway_clarify(entry->clarify_id, coerced);
    free(coerced);
    return ok;
}


/* === dissolved from ports_wrappers.c === */
/* PoP: tools_clarify_gateway_resolve_clarify_timeout @ tools/clarify_gateway.py:resolve_clarify_timeout */
/* Clarify timeout in seconds, the single source of truth for every surface:
 *   clarify.timeout (when explicitly set and not null)  ->  agent.clarify_timeout
 *   ->  90.  ``<= 0`` is kept verbatim (unlimited); anything non-numeric is 90.
 *
 * The former body printed the answer and returned 0, used 3600 as the default
 * (Python: 90) and echoed the raw string, so a config of "abc" produced a 3600 s
 * wait instead of 90 and the caller never received the number at all. */
static bool clarify_strict_int(const char *s, int *out) {
    if (!s) return false;
    const char *p = s;
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
    int sign = 1;
    if (*p == '+' || *p == '-') { if (*p == '-') sign = -1; p++; }
    if (!isdigit((unsigned char)*p)) return false;
    long long v = 0;
    bool last_digit = false;
    for (; *p; p++) {
        if (isdigit((unsigned char)*p)) { v = v * 10 + (*p - '0'); last_digit = true; }
        else if (*p == '_' && last_digit) { last_digit = false; }   /* Python allows 1_0 */
        else break;
    }
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
    if (*p || !last_digit) return false;
    *out = (int)(sign * v);
    return true;
}

int tools_clarify_gateway_resolve_clarify_timeout(const char *config_json) {
    const int fallback = 90;
    if (!config_json || !*config_json) return fallback;
    json_t *cfg = json_parse(config_json, NULL);
    if (!cfg) return fallback;

    json_t *raw = NULL;
    json_t *clar = json_obj_get(cfg, "clarify");
    if (clar && clar->type == JSON_OBJECT) raw = json_obj_get(clar, "timeout");
    if (!raw || raw->type == JSON_NULL) {            /* Python: `raw is None` */
        json_t *ag = json_obj_get(cfg, "agent");
        raw = (ag && ag->type == JSON_OBJECT) ? json_obj_get(ag, "clarify_timeout") : NULL;
        if (!raw) { json_free(cfg); return fallback; }
    }

    int out = fallback;
    switch (raw->type) {
    case JSON_NUMBER: out = (int)raw->num_val; break;   /* int(3.9) == 3 */
    case JSON_BOOL:   out = raw->bool_val ? 1 : 0; break;
    case JSON_STRING: if (!clarify_strict_int(raw->str_val, &out)) out = fallback; break;
    default:          out = fallback; break;            /* list/dict: TypeError -> 90 */
    }
    json_free(cfg);
    return out;
}

/* C analog of tools/clarify_gateway.py wait_for_response: block (bounded poll
 * on the registry — the C port has no asyncio Event) until the entry for
 * clarify_id is resolved or the timeout elapses. Returns a malloc'd copy of
 * the response, or NULL on timeout / unknown id. Mirrors the Python contract
 * used by gateway/run.py _clarify_send_then_wait. */
char *clarify_gateway_wait_for_response(const char *clarify_id, double timeout_s) {
    if (!clarify_id) return NULL;
    double deadline = timeout_s;
    if (deadline < 0.0) deadline = 0.0;
    for (double waited = 0.0; waited <= deadline; waited += 0.1) {
        clarify_entry_t *cur = g_entries;
        while (cur) {
            if (strcmp(cur->clarify_id, clarify_id) == 0 && !cur->is_active &&
                cur->response[0]) {
                return strdup(cur->response);
            }
            cur = cur->next;
        }
        struct timespec ts = { 0, 100 * 1000 * 1000 }; /* 100ms */
        nanosleep(&ts, NULL);
    }
    return NULL;
}

/* ── Fixture-shaped clarify port (batch 41) ────────────────────────── */

/* PoP: cg41_has_pending_json @ tools/clarify_gateway.py:has_pending */
/* fx = {"session_key": str, "index": {session: [cid]}, "entries": {cid: any}} */
bool cg41_has_pending_json(const json_t *fx) {
    const json_t *kv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "session_key") : NULL;
    const char *session = (kv && kv->type == JSON_STRING && kv->str_val) ? kv->str_val : "";
    const json_t *index = fx ? json_obj_get(fx, "index") : NULL;
    const json_t *entries = fx ? json_obj_get(fx, "entries") : NULL;
    const json_t *cids = index && index->type == JSON_OBJECT ? json_obj_get(index, session) : NULL;
    if (!cids || cids->type != JSON_ARRAY) return false;
    for (size_t i = 0; i < cids->c.count; i++) {
        const json_t *cid = cids->c.items[i];
        if (!cid || cid->type != JSON_STRING || !cid->str_val) continue;
        const json_t *e = entries && entries->type == JSON_OBJECT
            ? json_obj_get(entries, cid->str_val) : NULL;
        if (e && e->type != JSON_NULL) return true;
    }
    return false;
}
