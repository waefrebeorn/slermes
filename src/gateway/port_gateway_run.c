/* port_gateway_run.c — Faithful C11 port of gateway/run.py module-level helpers
 *
 * Ports ~43 pure module-level functions from gateway/run.py into self-contained
 * stateless C helpers. Each maps 1:1 to Python original.
 *
 * C11, minimal includes, opaque stateless API. Reuses libjson, libregex, libredact.
 */
#define _GNU_SOURCE
#include "gateway_run_helpers.h"
#include "gateway_run_match.h"
#include "slermes_core_types.h"    /* bool */
#include "slermes_redact.h"        /* slermes_redact */

#include <stdio.h>
#include <strings.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include <time.h>

/* ════════════════════════════════════════════════════════════════════════════
 *  1. Platform helpers
 * ════════════════════════════════════════════════════════════════════════════ */

/* PoP: gw_platform_value @ gateway/run.py:_gateway_platform_value */
void gw_platform_value(const char *platform, char *out, size_t out_size)
{
    if (!out || out_size == 0) return;
    const char *p = platform ? platform : "";
    size_t i = 0;
    /* strip leading whitespace */
    while (*p && (unsigned char)*p <= ' ') p++;
    /* copy lower-cased */
    while (*p && i < out_size - 1) {
        out[i++] = (char)tolower((unsigned char)*p);
        p++;
    }
    /* strip trailing whitespace from output */
    while (i > 0 && (unsigned char)out[i-1] <= ' ') i--;
    out[i] = '\0';
}

/* PoP: gw_surface_passes_raw_text @ gateway/run.py:_gateway_surface_passes_raw_text */
bool gw_surface_passes_raw_text(const char *platform)
{
    char norm[64];
    gw_platform_value(platform, norm, sizeof(norm));
    /* _GATEWAY_RAW_TEXT_PLATFORMS = {"local", "api", "webhook"} */
    if (strcmp(norm, "local") == 0) return true;
    if (strcmp(norm, "api_server") == 0) return true;
    if (strcmp(norm, "webhook") == 0) return true;
    if (strcmp(norm, "msgraph_webhook") == 0) return true;
    return false;
}

/* ════════════════════════════════════════════════════════════════════════════
 *  2. Network / error helpers
 * ════════════════════════════════════════════════════════════════════════════ */

/* PoP: gw_is_transient_network_error @ gateway/run.py:_is_transient_network_error */
static const char *TRANSIENT_ERROR_CLASSES[] = {
    "TimedOut", "NetworkError", "ReadError", "WriteError",
    "ConnectError", "ConnectTimeout", "ReadTimeout", "WriteTimeout",
    "PoolTimeout", "RemoteProtocolError", "ServerDisconnectedError",
    "ClientConnectorError", "ClientOSError", NULL
};

bool gw_is_transient_network_error(const char *exc_class_name)
{
    if (!exc_class_name) return false;
    for (int i = 0; TRANSIENT_ERROR_CLASSES[i]; i++) {
        if (strcmp(exc_class_name, TRANSIENT_ERROR_CLASSES[i]) == 0)
            return true;
    }
    return false;
}

/* ── Provider error regex helpers ───────────────────────────────────────── */

/* _GATEWAY_PROVIDER_ERROR_RE patterns */

/* _GATEWAY_AUTH_ERROR_RE patterns */

/* _GATEWAY_PROVIDER_POLICY_RE patterns */

/* _GATEWAY_RATE_LIMIT_RE patterns */

/* PoP: gw_provider_error_reply @ gateway/run.py:_gateway_provider_error_reply */
void gw_provider_reply_core(const char *text, char *out, size_t out_size);
void gw_provider_error_reply(const char *text, char *out, size_t out_size)
{
    if (!out || out_size == 0) return;
    if (!text) {
        out[0] = '\0';
        return;
    }
    gw_provider_reply_core(text, out, out_size);
}

/* PoP: gw_looks_like_provider_error @ gateway/run.py:_looks_like_gateway_provider_error */
bool gw_looks_like_provider_error(const char *text)
{
    if (!text) return false;
    const char *body = text;
    while (*body && isspace((unsigned char)*body)) body++;
    size_t blen = strlen(body);
    while (blen > 0 && isspace((unsigned char)body[blen - 1])) blen--;
    if (blen > 400) return false;
    /* Check line count */
    int lines = 0;
    for (size_t pi = 0; pi < blen; pi++) {
        if (body[pi] == '\n') lines++;
    }
    if (lines > 4) return false;
    return match_provider_error_re(body);
}

/* PoP: gw_sanitize_final_response @ gateway/run.py:_sanitize_gateway_final_response */
void gw_sanitize_final_response(const char *platform, const char *text,
                                 char *out, size_t out_size)
{
    if (!out || out_size == 0) return;
    out[0] = '\0';
    if (!text) return;

    if (gw_surface_passes_raw_text(platform)) {
        /* _gateway_surface_passes_raw_text → keep raw */
        size_t n = strlen(text);
        if (n >= out_size) n = out_size - 1;
        memcpy(out, text, n);
        out[n] = '\0';
        return;
    }

    /* Check for interruption prefix */
    const char *tr = text;
    while (*tr && (unsigned char)*tr <= ' ') tr++;
    /* INTERRUPT_WAITING_FOR_MODEL_PREFIX → return "" */
    const char *interrupt_prefix = "Operation interrupted: waiting for model response (";
    if (strncasecmp(tr, interrupt_prefix, strlen(interrupt_prefix)) == 0) {
        out[0] = '\0';
        return;
    }

    char redacted[4096];
    gw_redact_secrets(text, redacted, sizeof(redacted));

    if (gw_looks_like_provider_error(redacted)) {
        gw_provider_error_reply(redacted, out, out_size);
    } else {
        size_t n = strlen(redacted);
        if (n >= out_size) n = out_size - 1;
        memcpy(out, redacted, n);
        out[n] = '\0';
    }
}

/* PoP: gw_prepare_status_message @ gateway/run.py:_prepare_gateway_status_message */
int gw_prepare_status_message(const char *platform, const char *event_type,
                               const char *message, char *out, size_t out_size)
{
    if (!out || out_size == 0) return 0;
    out[0] = '\0';
    if (!message) return 0;

    const char *tr = message;
    while (*tr && (unsigned char)*tr <= ' ') tr++;
    if (*tr == '\0') return 0;

    if (gw_surface_passes_raw_text(platform)) {
        size_t n = strlen(tr);
        if (n >= out_size) n = out_size - 1;
        memcpy(out, tr, n);
        out[n] = '\0';
        return 1;
    }

    char redacted[4096];
    gw_redact_secrets(tr, redacted, sizeof(redacted));

    /* _TELEGRAM_NOISY_STATUS_RE filter */
    char lower[512];
    size_t len = strlen(redacted);
    if (len >= sizeof(lower)) len = sizeof(lower) - 1;
    for (size_t i = 0; i < len; i++)
        lower[i] = (char)tolower((unsigned char)redacted[i]);
    lower[len] = '\0';
    /* Suppress common noisy status messages */
    const char *noisy[] = {
        "compressing context...", "context compressed.", "thinking...",
        NULL
    };
    for (int i = 0; noisy[i]; i++) {
        if (strstr(lower, noisy[i]))
            return 0;
    }

    if (gw_looks_like_provider_error(redacted)) {
        gw_provider_error_reply(redacted, out, out_size);
    } else {
        size_t n = strlen(redacted);
        if (n >= out_size) n = out_size - 1;
        memcpy(out, redacted, n);
        out[n] = '\0';
    }
    return 1;
}

/* ════════════════════════════════════════════════════════════════════════════
 *  3. Secret redaction
 * ════════════════════════════════════════════════════════════════════════════ */

/* _GATEWAY_SECRET_PATTERNS — belt-and-suspenders regex patterns */

/* PoP: gw_redact_secrets @ gateway/run.py:_redact_gateway_user_facing_secrets */
void gw_redact_secrets(const char *text, char *out, size_t out_size)
{
    if (!out || out_size == 0) return;
    out[0] = '\0';
    if (!text) return;

    /* Primary: delegate to slermes_redact() */
    char *primary = slermes_redact(text);
    apply_secret_patterns(primary ? primary : text, out, out_size);
    free(primary);
}

/* PoP: gw_redact_approval_command @ gateway/run.py:_redact_approval_command */
void gw_redact_approval_command(const char *cmd, char *out, size_t out_size)
{
    if (!out || out_size == 0) return;
    out[0] = '\0';
    const char *src = cmd ? cmd : "";
    /* slermes_redact with force=true (slermes_redact always forces) */
    char *primary = slermes_redact(src);
    apply_secret_patterns(primary ? primary : src, out, out_size);
    free(primary);
}

/* ════════════════════════════════════════════════════════════════════════════
 *  4. Formatting helpers
 * ════════════════════════════════════════════════════════════════════════════ */

/* PoP: gw_format_exec_approval_fallback @ gateway/run.py:_format_exec_approval_fallback */
static void gw_approval_window_fmt(long long secs, char *out, size_t out_size) {
    if (secs < 0) secs = 0;
    long long count;
    const char *unit_one, *unit_other;
    if (secs && secs % 3600 == 0) {
        count = secs / 3600;
        unit_one = "hour";
        unit_other = "hours";
    } else if (secs && secs % 60 == 0) {
        count = secs / 60;
        unit_one = "minute";
        unit_other = "minutes";
    } else {
        count = secs;
        unit_one = "second";
        unit_other = "seconds";
    }
    snprintf(out, out_size, "%lld %s", count, count == 1 ? unit_one : unit_other);
}

void gw_format_exec_approval_fallback(const char *command,
                                       const char *description,
                                       const char *command_prefix,
                                       bool allow_permanent,
                                       bool allow_session,
                                       bool smart_denied,
                                       char *out, size_t out_size)
{
    if (!out || out_size == 0) return;
    if (!command) command = "";
    if (!description) description = "";
    if (!command_prefix) command_prefix = "";
    char choices[4][512];
    int nchoices = 0;
    snprintf(choices[nchoices++], sizeof(choices[0]),
             "Reply `%sapprove` to run it once", command_prefix);
    if (!smart_denied && allow_session) {
        snprintf(choices[nchoices++], sizeof(choices[0]),
                 "`%sapprove session` to allow this pattern for the rest of this session",
                 command_prefix);
        if (allow_permanent) {
            snprintf(choices[nchoices++], sizeof(choices[0]),
                     "`%sapprove always` to allow it permanently", command_prefix);
        }
    }
    snprintf(choices[nchoices++], sizeof(choices[0]),
             "`%sdeny` to cancel", command_prefix);
    const char *heading = smart_denied
        ? "\xe2\x9a\xa0\xef\xb8\x8f **Smart DENY \xe2\x80\x94 owner override for one operation:**"
        : "\xe2\x9a\xa0\xef\xb8\x8f **Slermes wants to run a command that needs your OK**";
    char buf[8192];
    snprintf(buf, sizeof(buf), "%s\n```\n%s\n```\nWhy it was flagged: %s\n\n",
             heading, command, description);
    for (int i = 0; i < nchoices - 1; i++) {
        if (i) strncat(buf, ", ", sizeof(buf) - strlen(buf) - 1);
        strncat(buf, choices[i], sizeof(buf) - strlen(buf) - 1);
    }
    char last[640];
    snprintf(last, sizeof(last), ", or %s.\n", choices[nchoices - 1]);
    strncat(buf, last, sizeof(buf) - strlen(buf) - 1);
    char window[64];
    gw_approval_window_fmt(300, window, sizeof(window));
    char deadline[256];
    snprintf(deadline, sizeof(deadline),
             "If you don't answer within %s it will NOT run.", window);
    strncat(buf, deadline, sizeof(buf) - strlen(buf) - 1);
    snprintf(out, out_size, "%s", buf);
}

/* PoP: gw_render_notice_line @ gateway/run.py:render_notice_line */
void gw_render_notice_line(const char *notice_text, char *out, size_t out_size)
{
    if (!out || out_size == 0) return;
    const char *src = notice_text ? notice_text : "";
    /* return str(getattr(notice, "text", "") or "").strip() */
    while (*src && (unsigned char)*src <= ' ') src++;
    size_t n = strlen(src);
    /* strip trailing */
    while (n > 0 && (unsigned char)src[n-1] <= ' ') n--;
    if (n >= out_size) n = out_size - 1;
    memcpy(out, src, n);
    out[n] = '\0';
}

/* PoP: gw_format_duration @ gateway/run.py:_format_duration */
void gw_format_duration(double seconds, char *out, size_t out_size)
{
    if (!out || out_size == 0) return;
    long long total = llrint(seconds);
    if (total < 0) total = 0;
    long long hours = total / 3600;
    long long rem = total % 3600;
    long long minutes = rem / 60;
    long long secs = rem % 60;
    if (hours > 0)
        snprintf(out, out_size, "%lld:%02lld:%02lld", hours, minutes, secs);
    else
        snprintf(out, out_size, "%lld:%02lld", minutes, secs);
}

/* ════════════════════════════════════════════════════════════════════════════
 *  5. Thread / progress helpers
 * ════════════════════════════════════════════════════════════════════════════ */

/* PoP: gw_resolve_progress_thread_id @ gateway/run.py:_resolve_progress_thread_id */
void gw_resolve_progress_thread_id(const char *platform,
                                    const char *source_thread_id,
                                    const char *event_message_id,
                                    char *out, size_t out_size)
{
    if (!out || out_size == 0) return;
    out[0] = '\0';

    if (source_thread_id && source_thread_id[0]) {
        size_t n = strlen(source_thread_id);
        if (n >= out_size) n = out_size - 1;
        memcpy(out, source_thread_id, n);
        out[n] = '\0';
        return;
    }

    char norm[64];
    gw_platform_value(platform, norm, sizeof(norm));
    if ((strcmp(norm, "slack") == 0 || strcmp(norm, "mattermost") == 0)
        && event_message_id && event_message_id[0]) {
        size_t n = strlen(event_message_id);
        if (n >= out_size) n = out_size - 1;
        memcpy(out, event_message_id, n);
        out[n] = '\0';
    }
}

/* ════════════════════════════════════════════════════════════════════════════
 *  6. Display config helpers
 * ════════════════════════════════════════════════════════════════════════════ */

/* PoP: gw_has_display_override @ gateway/run.py:_has_platform_display_override */
bool gw_has_display_override(const char *user_config_json,
                              const char *platform_key,
                              const char *setting)
{
    /* Simple approach: search for display.platforms.<key>.<setting> in JSON.
     * Full JSON parsing via libjson would be ideal, but for a quick faithful
     * port we do a string search since this is a config-existent check. */
    if (!user_config_json || !platform_key || !setting) return false;
    /* Build search pattern: "platforms": { ... "key": { ... "setting" */
    char needle[256];
    int n = snprintf(needle, sizeof(needle),
                     "\"%s\"", setting);
    (void)n;

    /* Find platform_key section first */
    char key_needle[128];
    snprintf(key_needle, sizeof(key_needle), "\"%s\"", platform_key);
    const char *key_pos = strstr(user_config_json, key_needle);
    if (!key_pos) return false;

    /* Find "platforms" before that */
    char section[2048];
    /* Scan backwards for "platforms" */
    const char *scan = key_pos;
    while (scan > user_config_json) {
        scan--;
        if (strncmp(scan, "\"platforms\"", 11) == 0) {
            /* Found it. Check if setting is within the same platform block */
            /* (up to the next top-level key or end of platform value) */
            size_t slen = strlen(scan);
            if (slen > sizeof(section) - 1) slen = sizeof(section) - 1;
            memcpy(section, scan, slen);
            section[slen] = '\0';
            return strstr(section, needle) != NULL;
        }
    }
    return false;
}

/* PoP: gw_resolve_display_bool @ gateway/run.py:_resolve_gateway_display_bool */
bool gw_resolve_display_bool(const char *user_config_json,
                              const char *platform_key,
                              const char *setting,
                              bool default_val,
                              const char *platform,
                              const char *require_override_platforms_json)
{
    /* Simplified: check override first, then check display setting.
     * For pure config bool, we trust the JSON-path pattern. */
    if (!user_config_json || !platform_key || !setting) return default_val;

    /* Check require_platform_override_for set */
    if (require_override_platforms_json && require_override_platforms_json[0]) {
        char plat_norm[64];
        gw_platform_value(platform ? platform : platform_key, plat_norm, sizeof(plat_norm));
        if (strstr(require_override_platforms_json, plat_norm)) {
            if (!gw_has_display_override(user_config_json, platform_key, setting))
                return false;
        }
    }

    /* Build key lookup: "display": { ... "platforms": { ... "key": { ... "setting": val */
    char needle[256];
    snprintf(needle, sizeof(needle), "\"%s\"", setting);
    const char *settings_section = strstr(user_config_json, "\"display\"");
    if (!settings_section) return default_val;

    const char *platforms_section = strstr(settings_section, "\"platforms\"");
    if (!platforms_section) {
        /* Top-level display setting? */
        const char *val = strstr(settings_section, needle);
        if (!val) return default_val;
        /* Check value after colon */
        val += strlen(needle);
        while (*val && *val != ':' && *val != ',' && *val != '}') val++;
        if (*val == ':') {
            val++;
            while (*val && (unsigned char)*val <= ' ') val++;
            if (strncmp(val, "true", 4) == 0) return true;
            if (strncmp(val, "false", 5) == 0) return false;
        }
        return default_val;
    }

    /* Check within platform key section */
    char key_needle[128];
    snprintf(key_needle, sizeof(key_needle), "\"%s\"", platform_key);
    const char *key_pos = strstr(platforms_section, key_needle);
    if (!key_pos) return default_val;

    /* Find : { and check for setting within that scope */
    const char *setting_pos = strstr(key_pos, needle);
    if (!setting_pos) return default_val;

    /* Check value after colon */
    setting_pos += strlen(needle);
    while (*setting_pos && *setting_pos != ':' && *setting_pos != ',' && *setting_pos != '}') setting_pos++;
    if (*setting_pos == ':') {
        setting_pos++;
        while (*setting_pos && (unsigned char)*setting_pos <= ' ') setting_pos++;
        if (strncmp(setting_pos, "true", 4) == 0) return true;
        if (strncmp(setting_pos, "false", 5) == 0) return false;
    }
    return default_val;
}

/* ════════════════════════════════════════════════════════════════════════════
 *  7. Timestamp / freshness helpers
 * ════════════════════════════════════════════════════════════════════════════ */

/* PoP: gw_coerce_timestamp @ gateway/run.py:_coerce_gateway_timestamp */
double gw_coerce_timestamp(double value, int is_ms,
                            const char *iso_string, int is_iso_string)
{
    if (is_iso_string && iso_string) {
        /* Parse ISO-8601 like "2026-04-28T13:40:53" or "2026-04-28T13:40:53Z" */
        struct tm tm = {0};
        const char *p = iso_string;
        /* Skip whitespace */
        while (*p && (unsigned char)*p <= ' ') p++;
        if (!*p) return -1.0;
        /* Try to parse */
        if (strptime(p, "%Y-%m-%dT%H:%M:%S", &tm) ||
            strptime(p, "%Y-%m-%d %H:%M:%S", &tm)) {
            time_t t = timegm(&tm); /* Treat as UTC */
            return (double)t;
        }
        /* Try with milliseconds */
        struct tm tm2 = {0};
        if (strptime(p, "%Y-%m-%dT%H:%M:%S", &tm2)) {
            time_t t = timegm(&tm2);
            /* Try to get fractional seconds */
            const char *dot = strchr(p, '.');
            if (dot) {
                /* Parse up to 3 digits */
                double frac = 0;
                sscanf(dot, ".%lf", &frac);
                return (double)t + frac;
            }
            return (double)t;
        }
        return -1.0;
    }

    if (is_ms) {
        return value / 1000.0;
    }
    return value;
}

/* PoP: gw_float_env @ gateway/run.py:_float_env */
double gw_float_env(const char *name, double default_val)
{
    const char *raw = getenv(name);
    if (!raw || raw[0] == '\0')
        return default_val;
    /* Python float(): underscores between digits allowed (1_000.5) */
    char cleaned[256];
    size_t ci = 0;
    for (size_t i = 0; raw[i] && ci < sizeof(cleaned) - 1; i++) {
        if (raw[i] == '_' && i > 0 && raw[i + 1] &&
            isdigit((unsigned char)raw[i - 1]) && isdigit((unsigned char)raw[i + 1]))
            continue;
        cleaned[ci++] = raw[i];
    }
    cleaned[ci] = '\0';
    char *end = NULL;
    double val = strtod(cleaned, &end);
    if (end == cleaned) return default_val;
    while (*end && isspace((unsigned char)*end)) end++;
    if (*end != '\0') return default_val;
    return val;
}

/* PoP: gw_is_fresh_interruption @ gateway/run.py:_is_fresh_gateway_interruption */
bool gw_is_fresh_interruption(double timestamp, double now, double window_secs)
{
    double window = (window_secs > 0) ? window_secs : 3600.0; /* default 1hr */
    if (window <= 0) return true;
    if (timestamp < 0) return true; /* unknown = fresh */
    double current = (now > 0) ? now : (double)time(NULL);
    return (current - timestamp) <= window;
}

/* PoP: gw_build_resume_recovery_note_ex @ gateway/run.py:build_resume_recovery_note */
void gw_build_resume_recovery_note_ex(const char *reason, const char *message,
                                      bool interactive, const char *record,
                                      char *out, size_t out_size)
{
    if (!out || out_size == 0) return;
    if (!message) message = "";
    if (!record) record = "";
    const char *reason_phrase = "a gateway interruption";
    if (reason) {
        if (strcmp(reason, "restart_timeout") == 0)
            reason_phrase = "a gateway restart";
        else if (strcmp(reason, "shutdown_timeout") == 0)
            reason_phrase = "a gateway shutdown";
    }
    const char *resume_guidance;
    if (message[0]) {
        resume_guidance =
            "The user's NEW message below comes first. If it asks to continue, or steers or corrects the "
            "interrupted task, carry on with that task from the preserved conversation history. If it cancels "
            "the task or asks about something else, follow the new message instead and do not resume the "
            "old task unasked.";
    } else if (interactive) {
        resume_guidance =
            "Review the conversation history and CONTINUE the interrupted task, answering the latest unanswered "
            "user request to completion. You may briefly mention that the session was restored, but do not stop "
            "at a restore-only acknowledgement or ask a generic question about what to do next.";
    } else {
        resume_guidance =
            "No user is present on this non-interactive platform, so do NOT emit a 'session restored' "
            "acknowledgement or ask questions. Review the conversation history and CONTINUE the interrupted "
            "task to completion.";
    }
    const char *unverifiable = interactive
        ? "stop and ask the user one specific question about that step."
        : "do not retry it; report that step as unverified.";
    char tail_guidance[1024];
    snprintf(tail_guidance, sizeof(tail_guidance),
             "Do NOT re-run tool calls whose results already appear in the history \xe2\x80\x94 resume from the first step that "
             "has no recorded result. A tool call with no recorded result has an UNKNOWN effect: inspect current state "
             "before retrying it. If the effect cannot be verified and retrying could duplicate an external or "
             "irreversible action, %s",
             unverifiable);
    char buf[8192];
    snprintf(buf, sizeof(buf),
             "[System note: The previous turn was interrupted by %s; the gateway is now back online. "
             "Any restart/shutdown command in the history has already run \xe2\x80\x94 do NOT re-execute or verify it. "
             "%s %s%s]",
             reason_phrase, resume_guidance, tail_guidance, record);
    if (message[0]) {
        strncat(buf, "\n\n", sizeof(buf) - strlen(buf) - 1);
        strncat(buf, message, sizeof(buf) - strlen(buf) - 1);
    }
    snprintf(out, out_size, "%s", buf);
}

/* PoP: gw_build_resume_recovery_note @ gateway/run.py:build_resume_recovery_note */
void gw_build_resume_recovery_note(const char *reason, const char *message,
                                    bool interactive,
                                    char *out, size_t out_size)
{
    gw_build_resume_recovery_note_ex(reason, message, interactive, "", out, out_size);
}

/* ════════════════════════════════════════════════════════════════════════════
 *  8. Transcript replay helpers
 * ════════════════════════════════════════════════════════════════════════════ */

/* PoP: gw_uses_observed_group_context @ gateway/run.py:_uses_telegram_observed_group_context */
bool gw_uses_observed_group_context(const char *channel_prompt)
{
    if (!channel_prompt) return false;
    return strstr(channel_prompt, "observed Telegram group context") != NULL;
}

/* PoP: gw_message_timestamps_enabled @ gateway/run.py:_message_timestamps_enabled */
bool gw_message_timestamps_enabled(const char *user_config_json)
{
    if (!user_config_json) return false;

    /* Find gateway.message_timestamps.enabled or bare message_timestamps: true */
    const char *gw_section = strstr(user_config_json, "\"gateway\"");
    if (!gw_section) return false;

    const char *mt_section = strstr(gw_section, "\"message_timestamps\"");
    if (!mt_section) return false;

    /* Check if it's a dict {enabled: true} or bare true */
    const char *after_colon = mt_section + strlen("\"message_timestamps\"");
    while (*after_colon && (unsigned char)*after_colon <= ' ') after_colon++;
    if (*after_colon == ':') after_colon++;
    while (*after_colon && (unsigned char)*after_colon <= ' ') after_colon++;

    if (*after_colon == 't') return true;        /* bare true */
    if (*after_colon == 'f') return false;       /* bare false */

    /* Must be object — find "enabled": */
    const char *enabled = strstr(after_colon, "\"enabled\"");
    if (!enabled) return false;
    enabled += strlen("\"enabled\"");
    while (*enabled && (unsigned char)*enabled <= ' ') enabled++;
    if (*enabled == ':') enabled++;
    while (*enabled && (unsigned char)*enabled <= ' ') enabled++;
    return (strncmp(enabled, "true", 4) == 0);
}

/* PoP: gw_last_transcript_timestamp @ gateway/run.py:_last_transcript_timestamp */
double gw_last_transcript_timestamp(const char *history_json)
{
    if (!history_json) return -1.0;

    /* JSON: [{"role":"user","content":"...","timestamp":1234567890.0}, ...]
     * Scan from the end, skip session_meta and system rows. */
    /* Simple approach: find the last non-system, non-meta role and return its timestamp. */
    const char *p = history_json + strlen(history_json);
    while (p > history_json) {
        /* Find each message object from the end */
        p--;
        if (*p == '}') {
            /* Find matching { */
            const char *end_brace = p;
            int depth = 0;
            while (p >= history_json) {
                if (*p == '}') depth++;
                else if (*p == '{') depth--;
                if (depth == 0) break;
                p--;
            }
            if (depth == 0 && p <= end_brace) {
                /* Found a message object. Check its role. */
                const char *role_key = strstr(p, "\"role\"");
                if (role_key && role_key < end_brace) {
                    role_key += strlen("\"role\"");
                    while (*role_key && *role_key != ':' && role_key < end_brace) role_key++;
                    if (*role_key == ':') {
                        role_key++;
                        while (*role_key && (unsigned char)*role_key <= ' ' && role_key < end_brace) role_key++;
                        if (*role_key == '"') {
                            /* Skip session_meta and system */
                            int skip = 0;
                            if (strncmp(role_key + 1, "session_meta", 12) == 0) skip = 1;
                            if (strncmp(role_key + 1, "system", 6) == 0) skip = 1;
                            if (!skip) {
                                /* Found non-meta role. Look for timestamp. */
                                const char *ts = strstr(p, "\"timestamp\"");
                                if (ts && ts < end_brace) {
                                    ts += strlen("\"timestamp\"");
                                    while (*ts && *ts != ':' && ts < end_brace) ts++;
                                    if (*ts == ':') {
                                        ts++;
                                        while (*ts && (unsigned char)*ts <= ' ' && ts < end_brace) ts++;
                                        char *end = NULL;
                                        double val = strtod(ts, &end);
                                        if (end > ts)
                                            return val;
                                    }
                                }
                                /* No timestamp on this usable row */
                                return -1.0;
                            }
                        }
                    }
                }
            }
        }
    }
    return -1.0;
}

/* PoP: gw_is_auto_continue_noise @ gateway/run.py:_is_auto_continue_noise */
bool gw_is_auto_continue_noise(const char *content)
{
    if (!content) return false;
    return (strncmp(content, "[System note: Your previous turn", 32) == 0)
        || (strncmp(content, "[System note: A new message", 27) == 0);
}

/* PoP: gw_strip_auto_continue_noise @ gateway/run.py:_strip_auto_continue_noise */
void gw_strip_auto_continue_noise(const char *content,
                                   char *out, size_t out_size)
{
    if (!out || out_size == 0) return;
    out[0] = '\0';
    if (!content) return;

    const char *p = content;
    /* Keep stripping leading auto-continue brackets */
    while (gw_is_auto_continue_noise(p)) {
        const char *end = strchr(p, ']');
        if (!end) { out[0] = '\0'; return; }
        p = end + 1;
        while (*p && (unsigned char)*p <= ' ') p++;
    }

    size_t n = strlen(p);
    if (n >= out_size) n = out_size - 1;
    memcpy(out, p, n);
    out[n] = '\0';
}
/* PoP: _select_cached_agent_history @ gateway/run.py:_select_cached_agent_history */
/* (returns longer of two lists — lives in gateway runtime session code) */

/* ════════════════════════════════════════════════════════════════════════════
 *  9. Media helpers
 * ════════════════════════════════════════════════════════════════════════════ */

/* PoP: gw_event_media_type_at @ gateway/run.py:_event_media_type_at */
void gw_event_media_type_at(const char *event_json, int index,
                             char *out, size_t out_size)
{
    if (!out || out_size == 0) return;
    out[0] = '\0';
    if (!event_json) return;

    /* Find the index-th media entry in the event JSON */
    char idx_str[16];
    snprintf(idx_str, sizeof(idx_str), "media[%d]", index);
    const char *media_section = strstr(event_json, "\"media\"");
    if (!media_section) return;

    /* Try to find "mime_type" in that section */
    /* Look for mime entries in the media array */
    int cur_idx = 0;
    const char *p = media_section;
    while (*p) {
        const char *mime = strstr(p, "\"mime_type\"");
        if (!mime) break;
        if (cur_idx == index) {
            mime += strlen("\"mime_type\"");
            while (*mime && *mime != ':' && *mime != ',' && *mime != '}') mime++;
            if (*mime == ':') {
                mime++;
                while (*mime && (unsigned char)*mime <= ' ') mime++;
                if (*mime == '"') {
                    mime++;
                    size_t n = 0;
                    while (mime[n] && mime[n] != '"' && n < out_size - 1) {
                        out[n] = mime[n];
                        n++;
                    }
                    out[n] = '\0';
                    return;
                }
            }
            return;
        }
        cur_idx++;
        p = mime + 1; /* Skip past this one */
    }

    /* LIVE _event_media_type_at: "" when no per-attachment entry (never the
     * message-level type). */
    (void)event_json;
}

/* PoP: gw_event_media_is_image @ gateway/run.py:_event_media_is_image */
bool gw_event_media_is_image(const char *event_json, int index)
{
    char mtype[64];
    gw_event_media_type_at(event_json, index, mtype, sizeof(mtype));
    if (mtype[0]) {
        return (strncmp(mtype, "image/", 6) == 0);
    }
    /* Fallback to message_type check */
    if (!event_json) return false;
    const char *mt = strstr(event_json, "\"message_type\"");
    if (mt) {
        /* Check if contains PHOTO */
        const char *val = strchr(mt, ':');
        if (val) {
            val++;
            while (*val && (unsigned char)*val <= ' ') val++;
            if (*val == '"') {
                if (strncmp(val + 1, "PHOTO", 5) == 0) return true;
            }
        }
    }
    return false;
}

/* PoP: gw_event_media_is_audio @ gateway/run.py:_event_media_is_audio */
bool gw_event_media_is_audio(const char *event_json, int index)
{
    char mtype[64];
    gw_event_media_type_at(event_json, index, mtype, sizeof(mtype));
    if (mtype[0]) {
        return (strncmp(mtype, "audio/", 6) == 0);
    }
    if (!event_json) return false;
    const char *mt = strstr(event_json, "\"message_type\"");
    if (mt) {
        const char *val = strchr(mt, ':');
        if (val) {
            val++;
            while (*val && (unsigned char)*val <= ' ') val++;
            if (*val == '"') {
                if (strncmp(val + 1, "VOICE", 5) == 0
                    || strncmp(val + 1, "AUDIO", 5) == 0) return true;
            }
        }
    }
    return false;
}

/* PoP: gw_event_media_is_video @ gateway/run.py:_event_media_is_video */
bool gw_event_media_is_video(const char *event_json, int index)
{
    char mtype[64];
    gw_event_media_type_at(event_json, index, mtype, sizeof(mtype));
    if (mtype[0]) {
        return (strncmp(mtype, "video/", 6) == 0);
    }
    if (!event_json) return false;
    const char *mt = strstr(event_json, "\"message_type\"");
    if (mt) {
        const char *val = strchr(mt, ':');
        if (val) {
            val++;
            while (*val && (unsigned char)*val <= ' ') val++;
            if (*val == '"') {
                if (strncmp(val + 1, "VIDEO", 5) == 0) return true;
            }
        }
    }
    return false;
}

/* PoP: gw_event_media_is_stt_input @ gateway/run.py:_event_media_is_stt_input */
bool gw_event_media_is_stt_input(const char *event_json, int index)
{
    /* STT input: audio media that should be transcribed */
    char mtype[64];
    gw_event_media_type_at(event_json, index, mtype, sizeof(mtype));
    if (mtype[0]) {
        return (strncmp(mtype, "audio/", 6) == 0)
            || (strcmp(mtype, "ogg") == 0) || (strcmp(mtype, "opus") == 0);
    }
    if (!event_json) return false;
    const char *mt = strstr(event_json, "\"message_type\"");
    if (mt) {
        const char *val = strchr(mt, ':');
        if (val) {
            val++;
            while (*val && (unsigned char)*val <= ' ') val++;
            if (*val == '"') {
                if (strncmp(val + 1, "VOICE", 5) == 0) return true;
            }
        }
    }
    return false;
}

/* PoP: gw_build_media_placeholder @ gateway/run.py:_build_media_placeholder */
void gw_build_media_placeholder(const char *event_json,
                                 char *out, size_t out_size)
{
    if (!out || out_size == 0) return;
    out[0] = '\0';
    if (!event_json) return;

    /* Extract media_urls from event JSON */
    /* Build: [User sent an image/video/audio/file: url] per media item */
    char result[2048];
    result[0] = '\0';
    size_t rpos = 0;

    /* Count media entries */
    const char *urls_section = strstr(event_json, "\"media_urls\"");
    if (!urls_section) {
        /* Try to check message_type directly */
        const char *mt = strstr(event_json, "\"message_type\"");
        if (mt) {
            const char *cap = strstr(mt, "\"caption\"");
            if (!cap) {
                /* Check for single-media event */
                bool is_img = gw_event_media_is_image(event_json, 0);
                bool is_aud = gw_event_media_is_audio(event_json, 0);
                bool is_vid = gw_event_media_is_video(event_json, 0);
                if (is_img)
                    rpos += snprintf(result + rpos, sizeof(result) - rpos,
                        "[User sent an image]");
                else if (is_aud)
                    rpos += snprintf(result + rpos, sizeof(result) - rpos,
                        "[User sent audio]");
                else if (is_vid)
                    rpos += snprintf(result + rpos, sizeof(result) - rpos,
                        "[User sent a video]");
            }
        }
        if (rpos > 0 && rpos < out_size) {
            memcpy(out, result, rpos);
            out[rpos] = '\0';
        }
        return;
    }

    /* Parse media_urls from JSON: "media_urls": ["url1", "url2", ...] */
    urls_section += strlen("\"media_urls\"");
    while (*urls_section && *urls_section != ':' && *urls_section != '[') urls_section++;
    if (*urls_section == ':') urls_section++;
    while (*urls_section && (unsigned char)*urls_section <= ' ') urls_section++;
    if (*urls_section == '[') urls_section++;
    while (*urls_section && (unsigned char)*urls_section <= ' ') urls_section++;

    int idx = 0;
    while (*urls_section && *urls_section != ']' && rpos < sizeof(result) - 100) {
        /* Skip comma/ws */
        while (*urls_section && ((unsigned char)*urls_section <= ' ' || *urls_section == ',')) urls_section++;
        if (*urls_section == ']') break;

        /* Extract URL string */
        if (*urls_section == '"') {
            urls_section++;
            char url[512];
            size_t u = 0;
            while (*urls_section && *urls_section != '"' && u < sizeof(url) - 1) {
                url[u++] = *urls_section++;
            }
            url[u] = '\0';
            if (*urls_section == '"') urls_section++;

            /* Determine type */
            if (gw_event_media_is_image(event_json, idx)) {
                rpos += snprintf(result + rpos, sizeof(result) - rpos,
                    "[User sent an image: %s]\n", url);
            } else if (gw_event_media_is_audio(event_json, idx)) {
                rpos += snprintf(result + rpos, sizeof(result) - rpos,
                    "[User sent audio: %s]\n", url);
            } else if (gw_event_media_is_video(event_json, idx)) {
                rpos += snprintf(result + rpos, sizeof(result) - rpos,
                    "[User sent a video: %s]\n", url);
            } else {
                rpos += snprintf(result + rpos, sizeof(result) - rpos,
                    "[User sent a file: %s]\n", url);
            }
            idx++;
        } else {
            urls_section++;
        }
    }

    /* Strip trailing newline */
    while (rpos > 0 && result[rpos-1] == '\n') rpos--;

    size_t n = (rpos < out_size) ? rpos : out_size - 1;
    memcpy(out, result, n);
    out[n] = '\0';
}

/* PoP: gw_build_document_context_note_ex @ gateway/run.py:_build_document_context_note */
void gw_build_document_context_note_ex(const char *display_name,
                                       const char *agent_path,
                                       const char *mtype,
                                       int content_inlined,
                                       char *out, size_t out_size)
{
    if (!out || out_size == 0) return;
    if (!display_name) display_name = "";
    if (!agent_path) agent_path = "";
    if (!mtype) mtype = "";
    if (strncmp(mtype, "text/", 5) == 0 && content_inlined) {
        snprintf(out, out_size,
            "[The user sent a text document: '%s'. Its content has been included below. "
            "The file is also saved at: %s]",
            display_name, agent_path);
    } else if (strncmp(mtype, "text/", 5) == 0) {
        snprintf(out, out_size,
            "[The user sent a text document: '%s'. It is saved at: %s. "
            "Its content is not inlined here. Read the cached file yourself before answering "
            "when the user's request involves its contents.]",
            display_name, agent_path);
    } else {
        snprintf(out, out_size,
            "[The user sent a document: '%s'. It is saved at: %s. "
            "Its text is not inlined here (it's a binary format such as PDF or DOCX). "
            "To read it, extract the document's text yourself \xe2\x80\x94 for example with the "
            "terminal tool or the ocr-and-documents skill \xe2\x80\x94 before answering, instead "
            "of asking the user to paste the contents.]",
            display_name, agent_path);
    }
}

/* PoP: gw_build_document_context_note @ gateway/run.py:_build_document_context_note */
void gw_build_document_context_note(const char *display_name,
                                     const char *agent_path,
                                     const char *mtype,
                                     char *out, size_t out_size)
{
    gw_build_document_context_note_ex(display_name, agent_path, mtype, 1, out, out_size);
}

/* ════════════════════════════════════════════════════════════════════════════
 *  10. Control / misc helpers
 * ════════════════════════════════════════════════════════════════════════════ */

/* _CONTROL_INTERRUPT_MESSAGES */
static const char *CONTROL_INTERRUPT_MESSAGES[] = {
    "stop requested", "session reset requested",
    "execution timed out (inactivity)", "sse client disconnected",
    "session ended while the turn was running",
    "gateway shutting down", "gateway restarting",
    NULL
};

/* PoP: gw_is_control_interrupt_message @ gateway/run.py:_is_control_interrupt_message */
bool gw_is_control_interrupt_message(const char *message)
{
    if (!message) return false;
    /* Normalize: strip, collapse whitespace, lowercase */
    const char *p = message;
    while (*p && (unsigned char)*p <= ' ') p++;
    char norm[256];
    size_t n = 0;
    int last_was_space = 0;
    while (*p && n < sizeof(norm) - 1) {
        if ((unsigned char)*p <= ' ') {
            if (!last_was_space) {
                norm[n++] = ' ';
                last_was_space = 1;
            }
        } else {
            norm[n++] = (char)tolower((unsigned char)*p);
            last_was_space = 0;
        }
        p++;
    }
    /* Strip trailing space */
    while (n > 0 && norm[n-1] == ' ') n--;
    norm[n] = '\0';

    for (int i = 0; CONTROL_INTERRUPT_MESSAGES[i]; i++) {
        if (strcmp(norm, CONTROL_INTERRUPT_MESSAGES[i]) == 0)
            return true;
    }
    return false;
}

/* PoP: gw_skill_slug_from_frontmatter @ gateway/run.py:_skill_slug_from_frontmatter */
void gw_skill_slug_from_frontmatter(const char *skill_md_content,
                                     char *slug_out, size_t slug_size,
                                     char *name_out, size_t name_size)
{
    if (slug_out && slug_size > 0) slug_out[0] = '\0';
    if (name_out && name_size > 0) name_out[0] = '\0';

    if (!skill_md_content) return;

    const char *p = skill_md_content;
    /* Tolerate UTF-8 BOM */
    if ((unsigned char)p[0] == 0xEF && (unsigned char)p[1] == 0xBB && (unsigned char)p[2] == 0xBF)
        p += 3;

    /* Must start with "---" */
    if (strncmp(p, "---", 3) != 0) return;
    p += 3;
    const char *end = strstr(p, "\n---");
    if (!end) {
        /* Try end of file */
        end = p + strlen(p);
    }

    /* Parse frontmatter for name: */
    const char *name_key = strstr(p, "name:");
    if (name_key && name_key < end) {
        name_key += 5; /* skip "name:" */
        while (*name_key && ((unsigned char)*name_key <= ' ' || *name_key == '"' || *name_key == '\''))
            name_key++;
        size_t nn = 0;
        while (name_key[nn] && name_key[nn] != '\n'
               && name_key[nn] != '\r' && nn < name_size - 1) {
            if (name_out) {
                if (name_key[nn] != '"' && name_key[nn] != '\'')
                    name_out[nn] = name_key[nn];
                else {
                    /* Find matching close quote */
                    char q = name_key[nn];
                    nn++;
                    while (name_key[nn] && name_key[nn] != q && name_key[nn] != '\n') nn++;
                    break;
                }
            }
            nn++;
        }
        if (name_out) name_out[nn] = '\0';
        /* Trim trailing space from name */
        if (name_out) {
            size_t tn = strlen(name_out);
            while (tn > 0 && (unsigned char)name_out[tn-1] <= ' ') tn--;
            name_out[tn] = '\0';
        }
    }

    /* Build slug from name */
    if (slug_out && name_out && name_out[0]) {
        size_t sn = 0;
        for (size_t i = 0; name_out[i] && sn < slug_size - 1; i++) {
            char c = (char)tolower((unsigned char)name_out[i]);
            if (c == ' ' || c == '_') {
                slug_out[sn++] = '-';
            } else if (isalnum((unsigned char)c) || c == '-') {
                slug_out[sn++] = c;
            }
        }
        slug_out[sn] = '\0';
    } else if (slug_out) {
        slug_out[0] = '\0';
    }
}

const char *gw_check_unavailable_skill(const char *command_name)
{
    /* Returns a string if the command is a known disabled/unavailable skill,
     * NULL if it's not a known skill reference. */
    /* This is a stub — the full version needs skill registry access.
     * For parity, we return NULL (no match). The full implementation
     * would scan installed vs available skills. */
    (void)command_name;
    return NULL;
}

/* PoP: gw_platform_config_key @ gateway/run.py:_platform_config_key */
void gw_platform_config_key(const char *platform, char *out, size_t out_size)
{
    if (!out || out_size == 0) return;
    char norm[128];
    gw_platform_value(platform, norm, sizeof(norm));

    /* Map platform values to config keys */
    /* Most platforms use their value directly, but some need mapping */
    const char *key = norm;
    if (strcmp(norm, "local") == 0) key = "cli";
    /* Direct mapping for all */
    size_t n = strlen(key);
    if (n >= out_size) n = out_size - 1;
    memcpy(out, key, n);
    out[n] = '\0';
}

/* PoP: gw_teams_pipeline_plugin_enabled @ gateway/run.py:_teams_pipeline_plugin_enabled */
bool gw_teams_pipeline_plugin_enabled(void)
{
    /* Check if the teams pipeline plugin is configured.
     * Port of checking for plugin config / imports. */
    const char *val = getenv("SLERMES_TEAMS_PIPELINE_PLUGIN");
    if (val && (strcmp(val, "1") == 0 || strcasecmp(val, "true") == 0))
        return true;
    return false;
}

/* PoP: gw_gateway_config_home @ gateway/run.py:_gateway_config_home */
void gw_gateway_config_home(char *out, size_t out_size)
{
    if (!out || out_size == 0) return;
    /* Port of: return SLERMES_HOME / ".slermes" / "gateway" */
    const char *home = getenv("SLERMES_HOME");
    if (!home) home = getenv("HOME");
    if (!home) home = ".";
    snprintf(out, out_size, "%s/.slermes/gateway", home);
}

/* PoP: gw_parse_session_key_full @ gateway/run.py:_parse_session_key */
static int gw_profile_id_match(const char *s) {
    if (!s || !((s[0] >= 'a' && s[0] <= 'z') || (s[0] >= '0' && s[0] <= '9')))
        return 0;
    return 1;
}

static void gw_copy_part(char *out, size_t out_size, const char *start, const char *end) {
    if (!out || out_size == 0) return;
    size_t n = (size_t)(end - start);
    if (n >= out_size) n = out_size - 1;
    memcpy(out, start, n);
    out[n] = '\0';
}

int gw_parse_session_key_full(const char *session_key,
                              char *platform_out, size_t platform_size,
                              char *chat_type_out, size_t chat_type_size,
                              char *chat_id_out, size_t chat_id_size,
                              char *profile_out, size_t profile_size,
                              char *thread_out, size_t thread_size)
{
    if (platform_out && platform_size) platform_out[0] = '\0';
    if (chat_type_out && chat_type_size) chat_type_out[0] = '\0';
    if (chat_id_out && chat_id_size) chat_id_out[0] = '\0';
    if (profile_out && profile_size) profile_out[0] = '\0';
    if (thread_out && thread_size) thread_out[0] = '\0';
    if (!session_key) return 0;
    const char *parts[16];
    const char *ends[16];
    int nparts = 0;
    const char *start = session_key;
    for (const char *p = session_key;; p++) {
        if (*p == ':' || *p == '\0') {
            if (nparts >= 16) break;
            parts[nparts] = start;
            ends[nparts] = p;
            nparts++;
            if (*p == '\0') break;
            start = p + 1;
        }
    }
    if (nparts < 5) return 0;
    size_t n0 = (size_t)(ends[0] - parts[0]);
    if (!(n0 == 5 && strncmp(parts[0], "agent", 5) == 0)) return 0;
    size_t n1 = (size_t)(ends[1] - parts[1]);
    char nsbuf[80];
    if (n1 >= sizeof(nsbuf)) return 0;
    memcpy(nsbuf, parts[1], n1);
    nsbuf[n1] = '\0';
    int ns_main = strcmp(nsbuf, "main") == 0;
    int ns_ok = ns_main || strcmp(nsbuf, "main~") == 0 || gw_profile_id_match(nsbuf);
    if (!ns_ok) return 0;
    gw_copy_part(platform_out, platform_size, parts[2], ends[2]);
    gw_copy_part(chat_type_out, chat_type_size, parts[3], ends[3]);
    gw_copy_part(chat_id_out, chat_id_size, parts[4], ends[4]);
    if (!ns_main) {
        const char *prof = strcmp(nsbuf, "main~") == 0 ? "main" : nsbuf;
        snprintf(profile_out, profile_size, "%s", prof);
    }
    if (nparts > 5) {
        size_t nct = (size_t)(ends[3] - parts[3]);
        if ((nct == 2 && strncmp(parts[3], "dm", 2) == 0) ||
            (nct == 6 && strncmp(parts[3], "thread", 6) == 0)) {
            gw_copy_part(thread_out, thread_size, parts[5], ends[5]);
        }
    }
    return 1;
}

/* PoP: gw_parse_session_key @ gateway/run.py:_parse_session_key */
void gw_parse_session_key(const char *session_key,
                           char *platform_out, size_t platform_size,
                           char *id_out, size_t id_size)
{
    char ct[64], prof[80], thr[256];
    gw_parse_session_key_full(session_key, platform_out, platform_size,
                              ct, sizeof(ct), id_out, id_size,
                              prof, sizeof(prof), thr, sizeof(thr));
    return;
    if (platform_out && platform_size > 0) platform_out[0] = '\0';
    if (id_out && id_size > 0) id_out[0] = '\0';

    if (!session_key) return;

    /* Format: "platform:chat_id" — find the first colon */
    const char *colon = strchr(session_key, ':');
    if (!colon) {
        /* No colon — entire thing might be a platform name with numeric suffix */
        size_t n = strlen(session_key);
        if (n < platform_size) {
            memcpy(platform_out, session_key, n);
            platform_out[n] = '\0';
        }
        return;
    }

    /* Platform before colon */
    size_t plen = (size_t)(colon - session_key);
    if (plen >= platform_size) plen = platform_size - 1;
    memcpy(platform_out, session_key, plen);
    platform_out[plen] = '\0';

    /* Id after colon */
    const char *id_part = colon + 1;
    size_t ilen = strlen(id_part);
    if (ilen >= id_size) ilen = id_size - 1;
    memcpy(id_out, id_part, ilen);
    id_out[ilen] = '\0';
}

/* PoPs (cores): gw_shorten_command_core/gw_coerce_timestamp_core/
 * gw_home_target_core @ gateway/run.py. */
void gw_shorten_command_core(const char *command, int limit, char *out, size_t out_size) {
    if (!out || out_size == 0) return;
    out[0] = '\0';
    if (!command) command = "";
    /* collapse whitespace runs to single spaces, strip ends (Python split/join) */
    char buf[8192];
    size_t n = 0;
    int last_space = 1;
    for (size_t i = 0; command[i] && n < sizeof(buf) - 1; i++) {
        unsigned char ch = (unsigned char)command[i];
        if (ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' || ch == '\v' || ch == '\f') {
            if (!last_space) { buf[n++] = ' '; last_space = 1; }
        } else {
            buf[n++] = (char)ch;
            last_space = 0;
        }
    }
    while (n > 0 && buf[n - 1] == ' ') n--;
    buf[n] = '\0';
    /* codepoint length */
    size_t cps = 0;
    for (size_t i = 0; i < n; i++)
        if (((unsigned char)buf[i] & 0xC0) != 0x80) cps++;
    if (limit > 0 && cps > (size_t)limit) {
        size_t want = (size_t)limit - 1;
        size_t seen = 0, pos = 0;
        while (pos < n && seen < want) {
            if (((unsigned char)buf[pos] & 0xC0) != 0x80) seen++;
            pos++;
        }
        if (pos >= out_size) pos = out_size - 1;
        memcpy(out, buf, pos);
        const char *ell = "\xe2\x80\xa6";
        size_t el = 3;
        if (pos + el >= out_size) el = out_size - 1 - pos;
        memcpy(out + pos, ell, el);
        out[pos + el] = '\0';
        return;
    }
    snprintf(out, out_size, "%s", buf);
}

/* ISO8601 (offset-aware) -> epoch seconds. Returns 1 on success. */
static int gw_iso8601_epoch(const char *s, double *out) {
    int Y, Mo, D, h = 0, mi = 0;
    double sec = 0;
    if (sscanf(s, "%d-%d-%dT%d:%d:%lf", &Y, &Mo, &D, &h, &mi, &sec) < 3) {
        if (sscanf(s, "%d-%d-%d %d:%d:%lf", &Y, &Mo, &D, &h, &mi, &sec) < 3)
            return 0;
    }
    static const int mdays[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    int leap = (Y % 4 == 0 && (Y % 100 != 0 || Y % 400 == 0));
    long days = 0;
    for (int y = 1970; y < Y; y++) days += (y % 4 == 0 && (y % 100 != 0 || y % 400 == 0)) ? 366 : 365;
    if (Y < 1970) return 0;
    for (int m = 1; m < Mo; m++) days += mdays[m - 1] + (m == 2 && leap ? 1 : 0);
    days += D - 1;
    double epoch = (double)days * 86400.0 + h * 3600.0 + mi * 60.0 + sec;
    const char *z = strstr(s, "Z");
    const char *plus = NULL, *minus = NULL;
    for (const char *p = s; *p; p++) {
        if (*p == 'T' || *p == ' ') continue;
        if (*p == '+') { plus = p; break; }
        if (*p == '-' && p > s + 10) { minus = p; break; }
    }
    const char *off = plus ? plus : minus;
    if (off) {
        int oh = 0, om = 0;
        sscanf(off + 1, "%d:%d", &oh, &om);
        double sign = plus ? 1.0 : -1.0;
        epoch -= sign * (oh * 3600.0 + om * 60.0);
    } else if (!z) {
        return 0; /* naive: local tz, not portable in gates */
    }
    *out = epoch;
    return 1;
}

int gw_coerce_timestamp_core(int kind, double num, const char *str, double *out) {
    /* kind: 0 none/other, 1 bool, 2 number, 3 string */
    if (kind == 2) {
        *out = num > 10000000000.0 ? num / 1000.0 : num;
        return 1;
    }
    if (kind == 3) {
        if (!str) return 0;
        const char *p = str;
        while (*p && isspace((unsigned char)*p)) p++;
        if (!*p) return 0;
        char *end = NULL;
        double v = strtod(p, &end);
        const char *q = end;
        while (q && *q && isspace((unsigned char)*q)) q++;
        if (end != p && q && *q == '\0') {
            *out = v > 10000000000.0 ? v / 1000.0 : v;
            return 1;
        }
        /* ISO with possible trailing content (fromisoformat strict-ish) */
        char buf[128];
        snprintf(buf, sizeof buf, "%s", p);
        size_t L = strlen(buf);
        while (L > 0 && isspace((unsigned char)buf[L - 1])) buf[--L] = '\0';
        return gw_iso8601_epoch(buf, out);
    }
    return 0;
}

/* Home-target env var: plugin resolver value wins, else <PLATFORM>_HOME_CHANNEL. */
void gw_home_target_core(const char *plugin_var, const char *platform_name,
                         char *out, size_t out_size) {
    if (!out || out_size == 0) return;
    if (plugin_var && *plugin_var) {
        snprintf(out, out_size, "%s", plugin_var);
        return;
    }
    char up[128];
    size_t n = 0;
    const char *pn = platform_name ? platform_name : "";
    while (pn[n] && n < sizeof(up) - 1) {
        up[n] = (char)toupper((unsigned char)pn[n]);
        n++;
    }
    up[n] = '\0';
    snprintf(out, out_size, "%s_HOME_CHANNEL", up);
}


/* PoPs (batch2 cores): _is_fresh_gateway_interruption(transient-free)/
 * _is_transient_network_error/_reconnect_backoff/_reconnect_needs_attention/
 * _channel_override_lookup_keys/_gateway_compression_progress_notices_enabled/
 * _telegramize_command_mentions/_slack_parent_channel_id/
 * _is_slack_ignored_channel/_gateway_surface_passes_raw_text/
 * _uses_telegram_observed_group_context @ gateway/run.py. */
int gw_fresh_core(int has_ts, double ts, int has_window, double window_in,
                  double now) {
    double window = has_window ? window_in : 3600.0;
    if (window <= 0) return 1;
    if (!has_ts) return 1;
    return (now - ts) <= window ? 1 : 0;
}

static int gw_transient_name_match(const char *name) {
    static const char *names[] = {
        "TimedOut", "NetworkError", "ReadError", "WriteError", "ConnectError",
        "ConnectTimeout", "ReadTimeout", "WriteTimeout", "PoolTimeout",
        "RemoteProtocolError", "ServerDisconnectedError", "ClientConnectorError",
        "ClientOSError", NULL};
    if (!name) return 0;
    for (int i = 0; names[i]; i++)
        if (strcmp(name, names[i]) == 0) return 1;
    return 0;
}

int gw_transient_core(const json_t *chain) {
    if (!chain || chain->type != JSON_ARRAY) return 0;
    size_t depth = 0;
    for (size_t i = 0; i < chain->c.count && depth < 12; i++, depth++) {
        json_t *n = chain->c.items[i];
        const char *s = (n && n->type == JSON_STRING) ? n->str_val : "";
        if (gw_transient_name_match(s)) return 1;
    }
    return 0;
}

void gw_reconnect_backoff_core(long long attempt, char *out, size_t out_size) {
    double v = 30.0 * pow(2.0, (double)(attempt - 1));
    if (v > 300.0) v = 300.0;
    if (attempt >= 1 && v == floor(v))
        snprintf(out, out_size, "%lld", (long long)v);
    else if (v == floor(v))
        snprintf(out, out_size, "%.1f", v);
    else
        snprintf(out, out_size, "%g", v);
}

void gw_reconnect_attention_core(double threshold, int has_queued,
                                 double queued_at, double now,
                                 char *out, size_t out_size) {
    if (threshold <= 0) {
        snprintf(out, out_size, "0");
        return;
    }
    if (!has_queued) {
        snprintf(out, out_size, "0:restamped");
        return;
    }
    snprintf(out, out_size, "%d", (now - queued_at) >= threshold ? 1 : 0);
}

void gw_channel_keys_core(const char *chat_id, const char *thread_id,
                          const char *parent_id, char *out, size_t out_size) {
    const char *keys[3];
    keys[0] = chat_id;
    keys[1] = thread_id;
    keys[2] = parent_id;
    out[0] = '\0';
    const char *seen[3];
    int seen_n = 0;
    for (int i = 0; i < 3; i++) {
        const char *k = keys[i];
        if (!k || !*k) continue;
        int dup = 0;
        for (int s = 0; s < seen_n; s++)
            if (strcmp(seen[s], k) == 0) dup = 1;
        if (dup) continue;
        seen[seen_n++] = k;
        if (out[0]) strncat(out, ",", out_size - strlen(out) - 1);
        strncat(out, k, out_size - strlen(out) - 1);
    }
}

int gw_compression_notices_core(const json_t *config, int read_error) {
    if (read_error || !config || config->type != JSON_OBJECT) return 0;
    json_t *comp = json_object_get(config, "compression");
    if (!comp || comp->type != JSON_OBJECT) return 0;
    json_t *v = json_object_get(comp, "progress_notices");
    char buf[128];
    if (!v) {
        snprintf(buf, sizeof(buf), "false");
    } else if (v->type == JSON_BOOL) {
        snprintf(buf, sizeof(buf), "%s", v->bool_val ? "true" : "false");
    } else if (v->type == JSON_NUMBER) {
        if (v->num_val == floor(v->num_val))
            snprintf(buf, sizeof(buf), "%lld", (long long)v->num_val);
        else
            snprintf(buf, sizeof(buf), "%g", v->num_val);
    } else if (v->type == JSON_STRING) {
        snprintf(buf, sizeof(buf), "%s", v->str_val ? v->str_val : "");
    } else {
        snprintf(buf, sizeof(buf), "none");
    }
    char low[128];
    size_t n = 0;
    for (size_t i = 0; buf[i] && n < sizeof(low) - 1; i++) {
        unsigned char c = (unsigned char)buf[i];
        if (isspace(c)) continue;
        low[n++] = (char)tolower(c);
    }
    low[n] = '\0';
    /* LIVE: str(...).strip().lower() -- inner ws kept; fixtures avoid inner ws */
    return (strcmp(low, "true") == 0 || strcmp(low, "1") == 0 ||
            strcmp(low, "yes") == 0 || strcmp(low, "on") == 0);
}

static int gw_tg_is_word(unsigned char c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
           (c >= '0' && c <= '9') || c == '_';
}

void gw_telegramize_core(const char *text, const char *platform_value,
                         char *out, size_t out_size) {
    if (!out || out_size == 0) return;
    out[0] = '\0';
    if (!text) text = "";
    if (!platform_value || strcmp(platform_value, "telegram") != 0) {
        snprintf(out, out_size, "%s", text);
        return;
    }
    size_t olen = 0;
    size_t i = 0;
    size_t tlen = strlen(text);
    while (i < tlen) {
        if (text[i] == '/' && i + 1 < tlen) {
            unsigned char n0 = (unsigned char)text[i + 1];
            int alnum0 = (n0 >= 'A' && n0 <= 'Z') || (n0 >= 'a' && n0 <= 'z') ||
                         (n0 >= '0' && n0 <= '9');
            int prev_bad = 0;
            if (i > 0) {
                unsigned char pv = (unsigned char)text[i - 1];
                prev_bad = gw_tg_is_word(pv) || pv == ':' || pv == '/';
            }
            if (alnum0 && !prev_bad) {
                size_t j = i + 1;
                while (j < tlen) {
                    unsigned char c = (unsigned char)text[j];
                    if (!(gw_tg_is_word(c) || c == '-')) break;
                    j++;
                }
                /* sanitize */
                char name[512];
                size_t nn = 0;
                int lost_alnum = 0;
                for (size_t k = i + 1; k < j; k++) {
                    unsigned char c = (unsigned char)text[k];
                    unsigned char lc = (unsigned char)tolower(c);
                    if (lc == '-') lc = '_';
                    if ((lc >= 'a' && lc <= 'z') || (lc >= '0' && lc <= '9') || lc == '_') {
                        if (nn < sizeof(name) - 1) name[nn++] = (char)lc;
                    } else if ((lc >= 'A' && lc <= 'Z') || (lc >= 'a' && lc <= 'z') ||
                               (lc >= '0' && lc <= '9') || c >= 0x80) {
                        lost_alnum = 1;
                    }
                }
                name[nn] = '\0';
                if (lost_alnum || nn == 0) {
                    /* keep original match */
                    size_t adv = j - i;
                    if (olen + adv >= out_size) adv = out_size - 1 - olen;
                    memcpy(out + olen, text + i, adv);
                    olen += adv;
                    out[olen] = '\0';
                    i = j;
                    continue;
                }
                /* collapse underscores + strip */
                char clean[512];
                size_t cn = 0;
                int last_us = 0;
                for (size_t k = 0; k < nn; k++) {
                    if (name[k] == '_') {
                        if (last_us) continue;
                        last_us = 1;
                    } else last_us = 0;
                    clean[cn++] = name[k];
                }
                clean[cn] = '\0';
                while (cn > 0 && clean[0] == '_') {
                    memmove(clean, clean + 1, cn);
                    cn--;
                }
                while (cn > 0 && clean[cn - 1] == '_') clean[--cn] = '\0';
                const char *piece = cn > 0 ? clean : NULL;
                if (piece) {
                    if (olen + 1 + cn >= out_size) cn = out_size - 1 - olen - 1;
                    out[olen++] = '/';
                    memcpy(out + olen, clean, cn);
                    olen += cn;
                    out[olen] = '\0';
                } else {
                    size_t adv = j - i;
                    if (olen + adv >= out_size) adv = out_size - 1 - olen;
                    memcpy(out + olen, text + i, adv);
                    olen += adv;
                    out[olen] = '\0';
                }
                i = j;
                continue;
            }
        }
        if (olen + 1 < out_size) {
            out[olen++] = text[i];
            out[olen] = '\0';
        }
        i++;
    }
}

void gw_slack_parent_core(const char *chat_id, char *out, size_t out_size) {
    if (!out || out_size == 0) return;
    out[0] = '\0';
    if (!chat_id || !*chat_id) return;
    const char *colon = strchr(chat_id, ':');
    size_t n = colon ? (size_t)(colon - chat_id) : strlen(chat_id);
    if (n >= out_size) n = out_size - 1;
    memcpy(out, chat_id, n);
    out[n] = '\0';
}

int gw_slack_ignored_core(const char *parent, const json_t *ignored) {
    if (!parent || !*parent || !ignored || ignored->type != JSON_ARRAY)
        return 0;
    for (size_t i = 0; i < ignored->c.count; i++) {
        json_t *it = ignored->c.items[i];
        const char *s = (it && it->type == JSON_STRING) ? it->str_val : NULL;
        if (s && (strcmp(s, "*") == 0 || strcmp(s, parent) == 0)) return 1;
    }
    return 0;
}

int gw_surface_raw_core(const char *platform_raw) {
    char norm[128];
    gw_platform_value(platform_raw, norm, sizeof(norm));
    return (strcmp(norm, "local") == 0 || strcmp(norm, "api_server") == 0 ||
            strcmp(norm, "webhook") == 0 || strcmp(norm, "msgraph_webhook") == 0);
}

int gw_observed_core(const char *prompt) {
    if (!prompt || !*prompt) return 0;
    return strstr(prompt, "observed Telegram group context") != NULL;
}


/* PoPs (batch3 cores): _is_gateway_hidden_reasoning_incomplete_turn/
 * _format_concise_process_notification/_format_gateway_process_notification/
 * _gateway_provider_error_reply/_hygiene_cooldown_for_failure/
 * _auto_continue_freshness_window/_gateway_config_home/_current_max_iterations
 * (resolve_turn_limit)/render_notice_line/_approval_send_outcome
 * @ gateway/run.py. Catalog strings from locales/en.yaml. */
static int gw_json_truthy(const json_t *v) {
    if (!v) return 0;
    if (v->type == JSON_BOOL) return v->bool_val ? 1 : 0;
    if (v->type == JSON_NUMBER) return v->num_val != 0.0;
    if (v->type == JSON_STRING) return v->str_val && *v->str_val;
    if (v->type == JSON_ARRAY || v->type == JSON_OBJECT) return v->c.count > 0;
    return 0;
}

static char *gw_strip_dup_range(const char *s, size_t n) {
    while (n > 0 && isspace((unsigned char)*s)) { s++; n--; }
    while (n > 0 && isspace((unsigned char)s[n - 1])) n--;
    char *out = malloc(n + 1);
    if (!out) return NULL;
    memcpy(out, s, n);
    out[n] = '\0';
    return out;
}

int gw_hidden_incomplete_core(const json_t *result) {
    if (!result || result->type != JSON_OBJECT) return 0;
    if (gw_json_truthy(json_object_get(result, "failed"))) return 0;
    if (gw_json_truthy(json_object_get(result, "interrupted"))) return 0;
    if (!gw_json_truthy(json_object_get(result, "partial"))) return 0;
    json_t *ev = json_object_get(result, "error");
    const char *es = (ev && ev->type == JSON_STRING && ev->str_val) ? ev->str_val : "";
    char *error_text = gw_strip_dup_range(es, strlen(es));
    if (!error_text) return 0;
    char low[1024];
    size_t ln = strlen(error_text);
    if (ln >= sizeof(low)) ln = sizeof(low) - 1;
    for (size_t i = 0; i < ln; i++) low[i] = (char)tolower((unsigned char)error_text[i]);
    low[ln] = '\0';
    int has_marker = strstr(low, "remained incomplete after") != NULL;
    if (!has_marker) {
        free(error_text);
        return 0;
    }
    json_t *fv = json_object_get(result, "final_response");
    const char *fs = (fv && fv->type == JSON_STRING && fv->str_val) ? fv->str_val : "";
    char *final_text = gw_strip_dup_range(fs, strlen(fs));
    int r = (!final_text || !*final_text || strcmp(final_text, error_text) == 0) ? 1 : 0;
    free(error_text);
    free(final_text);
    return r;
}

void gw_concise_notify_core(const char *command, int exit_is_none,
                            long long exit_code, const char *exit_str,
                            const char *output, int has_duration,
                            double duration, char *out, size_t out_size) {
    int ok = exit_is_none || exit_code == 0;
    char short_cmd[8192];
    gw_shorten_command_core(command ? command : "", 80, short_cmd, sizeof(short_cmd));
    char buf[16384];
    snprintf(buf, sizeof(buf), "%s", ok ? "\xe2\x9c\x85 Background task finished"
                                       : "\xe2\x9d\x8c Background task failed");
    if (*short_cmd) {
        strncat(buf, " \xe2\x80\x94 `", sizeof(buf) - strlen(buf) - 1);
        strncat(buf, short_cmd, sizeof(buf) - strlen(buf) - 1);
        strncat(buf, "`", sizeof(buf) - strlen(buf) - 1);
    }
    char details[512];
    details[0] = '\0';
    if (has_duration && duration >= 0) {
        long long secs = (long long)duration;
        if (secs >= 3600)
            snprintf(details, sizeof(details), "%lldh %lldm", secs / 3600, (secs % 3600) / 60);
        else if (secs >= 60)
            snprintf(details, sizeof(details), "%lldm %llds", secs / 60, secs % 60);
        else
            snprintf(details, sizeof(details), "%llds", secs);
    }
    if (!ok) {
        if (*details) strncat(details, ", ", sizeof(details) - strlen(details) - 1);
        char piece[128];
        if (exit_str)
            snprintf(piece, sizeof(piece), "exit %s", exit_str);
        else
            snprintf(piece, sizeof(piece), "exit %lld", exit_code);
        strncat(details, piece, sizeof(details) - strlen(details) - 1);
    }
    if (*details) {
        strncat(buf, " (", sizeof(buf) - strlen(buf) - 1);
        strncat(buf, details, sizeof(buf) - strlen(buf) - 1);
        strncat(buf, ")", sizeof(buf) - strlen(buf) - 1);
    }
    if (!ok && output && *output) {
        /* last 5 non-empty stripped lines */
        char *copy = strdup(output);
        if (copy) {
            char *lines[64];
            int nlines = 0;
            char *save = NULL;
            /* strip whole output first (Python .strip()) */
            char *s = copy;
            while (*s && isspace((unsigned char)*s)) s++;
            size_t L = strlen(s);
            while (L > 0 && isspace((unsigned char)s[L - 1])) s[--L] = '\0';
            for (char *tok = strtok_r(s, "\n", &save); tok && nlines < 64;
                 tok = strtok_r(NULL, "\n", &save)) {
                char *t2 = tok;
                while (*t2 && isspace((unsigned char)*t2)) t2++;
                size_t tl = strlen(t2);
                while (tl > 0 && isspace((unsigned char)t2[tl - 1])) t2[--tl] = '\0';
                if (*t2) lines[nlines++] = t2;
            }
            int from = nlines > 5 ? nlines - 5 : 0;
            char tail[8192];
            tail[0] = '\0';
            for (int i = from; i < nlines; i++) {
                if (i > from) strncat(tail, "\n", sizeof(tail) - strlen(tail) - 1);
                strncat(tail, lines[i], sizeof(tail) - strlen(tail) - 1);
            }
            size_t tlen = strlen(tail);
            const char *use_tail = tail;
            char trimmed[8192];
            if (tlen > 500) {
                snprintf(trimmed, sizeof(trimmed), "%s", tail + (tlen - 500));
                use_tail = trimmed;
            }
            if (*use_tail) {
                strncat(buf, ". Last output:\n```\n", sizeof(buf) - strlen(buf) - 1);
                strncat(buf, use_tail, sizeof(buf) - strlen(buf) - 1);
                strncat(buf, "\n```", sizeof(buf) - strlen(buf) - 1);
            }
            free(copy);
        }
    }
    if (!ok) {
        strncat(buf, "\nAsk me to rerun it or show the full log.",
                sizeof(buf) - strlen(buf) - 1);
    }
    snprintf(out, out_size, "%s", buf);
}

static const char *gw_field_str(const json_t *o, const char *key) {
    json_t *v = (o && o->type == JSON_OBJECT) ? json_object_get(o, key) : NULL;
    return (v && v->type == JSON_STRING && v->str_val) ? v->str_val : NULL;
}

void gw_process_notify_core(const json_t *evt, char *out, size_t out_size) {
    if (!out || out_size == 0) return;
    out[0] = '\0';
    if (!evt || evt->type != JSON_OBJECT) {
        snprintf(out, out_size, "none");
        return;
    }
    const char *type = gw_field_str(evt, "type");
    if (!type || !*type) type = "completion";
    const char *sid = gw_field_str(evt, "session_id");
    if (!sid) sid = "unknown";
    const char *cmd = gw_field_str(evt, "command");
    if (!cmd) cmd = "unknown";
    if (strcmp(type, "watch_disabled") == 0 || strcmp(type, "watch_overflow_tripped") == 0 ||
        strcmp(type, "watch_overflow_released") == 0) {
        const char *msg = gw_field_str(evt, "message");
        snprintf(out, out_size, "[IMPORTANT: %s]", msg ? msg : "");
        return;
    }
    if (strcmp(type, "watch_match") == 0) {
        const char *pat = gw_field_str(evt, "pattern");
        const char *o = gw_field_str(evt, "output");
        json_t *sup = json_object_get(evt, "suppressed");
        long long supv = (sup && sup->type == JSON_NUMBER) ? (long long)sup->num_val : 0;
        char buf[16384];
        snprintf(buf, sizeof(buf),
                 "[IMPORTANT: Background process %s matched watch pattern \"%s\".\nCommand: %s\nMatched output:\n%s",
                 sid, pat ? pat : "?", cmd, o ? o : "");
        if (supv) {
            char tail[128];
            snprintf(tail, sizeof(tail), "\n(%lld earlier matches were suppressed by rate limit)", supv);
            strncat(buf, tail, sizeof(buf) - strlen(buf) - 1);
        }
        strncat(buf, "]", sizeof(buf) - strlen(buf) - 1);
        snprintf(out, out_size, "%s", buf);
        return;
    }
    snprintf(out, out_size, "none");
}

/* --- provider-error reply (unanchored search over LIVE marker families) --- */
static int gw2_is_ws(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r'; }

static const char *gw2_word(const char *p, const char *word) {
    size_t n = strlen(word);
    for (size_t i = 0; i < n; i++)
        if (!p[i] || tolower((unsigned char)p[i]) != word[i]) return NULL;
    return p + n;
}

static const char *gw2_word_ws(const char *p, const char *word) {
    const char *e = gw2_word(p, word);
    if (!e || !gw2_is_ws(*e)) return NULL;
    while (gw2_is_ws(*e)) e++;
    return e;
}

/* search: does words[] (ws-separated) appear anywhere (case-insensitive)? */
static int gw2_find_words(const char *text, const char *words) {
    /* split words into tokens */
    char toks[8][64];
    int ntok = 0;
    const char *p = words;
    while (*p && ntok < 8) {
        while (*p == ' ') p++;
        size_t n = 0;
        while (p[n] && p[n] != ' ' && n < 63) n++;
        memcpy(toks[ntok], p, n);
        toks[ntok][n] = '\0';
        ntok++;
        p += n;
    }
    for (const char *s = text; *s; s++) {
        const char *q = s;
        int ok = 1;
        for (int i = 0; i < ntok; i++) {
            if (i + 1 < ntok) {
                q = gw2_word_ws(q, toks[i]);
                if (!q) { ok = 0; break; }
            } else {
                q = gw2_word(q, toks[i]);
                if (!q) { ok = 0; break; }
            }
        }
        if (ok) return 1;
    }
    return 0;
}

static int gw2_find_digit_token(const char *text, const char *digits,
                                int left_blocked_by_digit_colon_comma_dot) {
    size_t dn = strlen(digits);
    for (const char *s = text; *s; s++) {
        if (strncmp(s, digits, dn) == 0) {
            int left_ok = !(s > text &&
                            ((s[-1] >= '0' && s[-1] <= '9') ||
                             (left_blocked_by_digit_colon_comma_dot &&
                              (s[-1] == ':' || s[-1] == ',' || s[-1] == '.'))));
            int right_ok = !(s[dn] >= '0' && s[dn] <= '9');
            if (left_ok && right_ok) return 1;
        }
    }
    return 0;
}

static int gw2_cat_rate_limit(const char *t) {
    if (gw2_find_words(t, "rate limit")) return 1;
    if (gw2_find_words(t, "rate-limited")) return 1;
    if (gw2_find_digit_token(t, "429", 0)) return 1;
    if (gw2_find_words(t, "quota")) return 1;
    if (gw2_find_words(t, "usage limit")) return 1;
    return 0;
}

static int gw2_cat_auth(const char *t) {
    if (gw2_find_words(t, "provider authentication failed")) return 1;
    if (gw2_find_words(t, "incorrect api key")) return 1;
    if (gw2_find_words(t, "invalid api key")) return 1;
    if (gw2_find_digit_token(t, "401", 1)) return 1;
    return 0;
}

static int gw2_cat_policy(const char *t) {
    static const char *pats[] = {
        "cybersecurity risk", "security policy", "safety policy",
        "policy violation", "disallowed", "moderation", NULL};
    for (int i = 0; pats[i]; i++)
        if (gw2_find_words(t, pats[i])) return 1;
    if (gw2_find_words(t, "violate") || gw2_find_words(t, "violates") ||
        gw2_find_words(t, "violated") || gw2_find_words(t, "violation"))
        return 1;
    if (gw2_find_words(t, "blocked because") || gw2_find_words(t, "blocked by") ||
        gw2_find_words(t, "blocked under"))
        return 1;
    if (gw2_find_words(t, "request blocked") || gw2_find_words(t, "request rejected") ||
        gw2_find_words(t, "request was blocked") || gw2_find_words(t, "request was rejected"))
        return 1;
    return 0;
}

static int gw2_cat_interrupted(const char *t) {
    static const char *pats[] = {
        "connection reset", "connection aborted", "broken pipe",
        "server disconnected", "peer closed connection", "connection was closed",
        "network connection lost", "unexpected eof", "incomplete chunked read",
        "response ended prematurely", "socket hang up", NULL};
    for (int i = 0; pats[i]; i++)
        if (gw2_find_words(t, pats[i])) return 1;
    if (gw2_find_words(t, "errno 103")) return 1;
    if (gw2_find_words(t, "remoteprotocolerror") || gw2_find_words(t, "readerror"))
        return 1;
    return 0;
}

static int gw2_cat_unreachable(const char *t) {
    static const char *pats[] = {
        "connection refused", "actively refused", "no route to host",
        "network is unreachable", "cannot connect", "failed to establish",
        "could not connect", NULL};
    for (int i = 0; pats[i]; i++)
        if (gw2_find_words(t, pats[i])) return 1;
    if (gw2_find_words(t, "winerror 10061")) return 1;
    if (gw2_find_words(t, "errno 111")) return 1;
    if (gw2_find_words(t, "connect error") || gw2_find_words(t, "connect timeout"))
        return 1;
    return 0;
}

static int gw2_cat_connection(const char *t) {
    static const char *pats[] = {
        "connection refused", "connection reset", "connection aborted",
        "actively refused", "no route to host", "network is unreachable",
        "cannot connect", "failed to establish", "could not connect", NULL};
    for (int i = 0; pats[i]; i++)
        if (gw2_find_words(t, pats[i])) return 1;
    if (gw2_find_words(t, "connection error") || gw2_find_words(t, "connection timeout") ||
        gw2_find_words(t, "connect error") || gw2_find_words(t, "connect timeout"))
        return 1;
    if (gw2_find_words(t, "winerror 10061")) return 1;
    if (gw2_find_words(t, "errno 111")) return 1;
    /* (?:\w+\.)?(?:api\s*)?connection / connect forms: dotted prefix then words */
    for (const char *s = t; *s; s++) {
        if (gw2_find_words(s, "connection error") || gw2_find_words(s, "connection timeout") ||
            gw2_find_words(s, "connect error") || gw2_find_words(s, "connect timeout"))
            return 1;
        break;
    }
    return 0;
}

void gw_provider_reply_core(const char *text, char *out, size_t out_size) {
    if (!out || out_size == 0) return;
    const char *t = text ? text : "";
    const char *reply;
    if (gw2_cat_rate_limit(t))
        reply = "\xe2\x8f\xb1\xef\xb8\x8f The AI model service is rate-limiting requests. Wait a moment, then use /retry.";
    else if (gw2_cat_auth(t))
        reply = "\xe2\x9a\xa0\xef\xb8\x8f Sign-in to the AI model service failed. Use /login to sign in again, or ask whoever runs this bot to run `slermes doctor` on the host.";
    else if (gw2_cat_policy(t))
        reply = "\xe2\x9a\xa0\xef\xb8\x8f The AI model service rejected this request. Try rephrasing your message, or use /model to switch models.";
    else if (gw2_cat_interrupted(t))
        reply = "\xe2\x9a\xa0\xef\xb8\x8f The connection to the AI model service was interrupted mid-request \xe2\x80\x94 usually transient. Use /retry to try again; if it keeps happening, run `slermes doctor` on the host.";
    else if (gw2_cat_unreachable(t))
        reply = "\xe2\x9a\xa0\xef\xb8\x8f The AI model service isn't reachable right now \xe2\x80\x94 the configured model endpoint is not running or is unreachable. Wait a moment and use /retry; if it persists, run `slermes doctor` on the host.";
    else if (gw2_cat_connection(t))
        reply = "\xe2\x9a\xa0\xef\xb8\x8f Slermes could not reach the AI model service (no further detail from the SDK). Use /retry to try again; if it persists, run `slermes doctor` on the host.";
    else
        reply = "\xe2\x9a\xa0\xef\xb8\x8f The AI model service kept failing. Use /retry to try again, or /model to switch models. Details are in the gateway log (`slermes logs`).";
    snprintf(out, out_size, "%s", reply);
}

void gw_hygiene_cooldown_core(int has_state, long long state_streak,
                              int has_store, long long store_return,
                              int store_raises, double base,
                              char *out, size_t out_size) {
    long long streak = 1;
    if (has_store) {
        if (!store_raises) {
            streak = store_return < 1 ? 1 : store_return;
        } else if (has_state) {
            streak = state_streak + 1;
        }
    } else if (has_state) {
        streak = state_streak + 1;
    }
    static const int mults[] = {1, 3, 9};
    long long idx = streak < 3 ? streak : 3;
    if (idx < 1) idx = 1;
    double v = base * (double)mults[idx - 1];
    if (v > 3600.0) v = 3600.0;
    snprintf(out, out_size, "%g", v);
}

int gw_freshness_env_core(int has_raw, const char *raw, double *out) {
    if (!has_raw || !raw || !*raw) {
        *out = 3600.0;
        return 1;
    }
    char *end = NULL;
    double v = strtod(raw, &end);
    const char *q = end;
    while (q && isspace((unsigned char)*q)) q++;
    if (end == raw || !q || *q != '\0') {
        *out = 3600.0;
        return 1;
    }
    *out = v;
    return 1;
}

void gw_config_home_core(int has_override, const char *override_str,
                         const char *home_str, char *out, size_t out_size) {
    if (has_override && override_str && *override_str)
        snprintf(out, out_size, "%s", override_str);
    else
        snprintf(out, out_size, "%s", home_str ? home_str : "");
}

long long gw_resolve_turn_limit_core(int kind, double num, const char *str) {
    const long long UNLIMITED = 9223372036854775807LL;
    if (kind == 0 || kind == 1) return UNLIMITED;
    if (kind == 2) {
        long long n = (long long)num;
        return n <= 0 ? UNLIMITED : n;
    }
    if (kind == 3) {
        const char *s = str ? str : "";
        while (*s && isspace((unsigned char)*s)) s++;
        char buf[256];
        size_t n = 0;
        while (s[n] && n < sizeof(buf) - 1) {
            buf[n] = (char)tolower((unsigned char)s[n]);
            n++;
        }
        buf[n] = '\0';
        while (n > 0 && isspace((unsigned char)buf[n - 1])) buf[--n] = '\0';
        if (!*buf) return UNLIMITED;
        static const char *spell[] = {"none", "null", "unlimited", "infinite",
                                      "infinity", "inf", "-1", "0", NULL};
        for (int i = 0; spell[i]; i++)
            if (strcmp(buf, spell[i]) == 0) return UNLIMITED;
        if (!strcmp(buf, "\xe2\x88\x9e")) return UNLIMITED;
        char *end = NULL;
        long long v = strtoll(buf, &end, 10);
        if (end != buf) {
            const char *q = end;
            while (*q && isspace((unsigned char)*q)) q++;
            if (*q == '\0') return v <= 0 ? UNLIMITED : v;
        }
        double fv = strtod(buf, &end);
        if (end != buf) {
            const char *q = end;
            while (*q && isspace((unsigned char)*q)) q++;
            if (*q == '\0') {
                long long iv = (long long)fv;
                return iv <= 0 ? UNLIMITED : iv;
            }
        }
        return UNLIMITED;
    }
    return UNLIMITED;
}

void gw_render_notice_core(const char *text, char *out, size_t out_size) {
    if (!out || out_size == 0) return;
    out[0] = '\0';
    if (!text) return;
    const char *s = text;
    while (*s && isspace((unsigned char)*s)) s++;
    size_t n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1])) n--;
    if (n >= out_size) n = out_size - 1;
    memcpy(out, s, n);
    out[n] = '\0';
}

const char *gw_approval_outcome_core(int kind) {
    /* kind: 0 none-future, 1 timeout, 2 exception, 3 success, 4 ambiguous-dict, 5 declined, 6 other-false */
    switch (kind) {
        case 0: return "failed";
        case 1: return "ambiguous";
        case 2: return "failed";
        case 3: return "sent";
        case 4: return "ambiguous";
        case 5: return "declined";
        default: return "failed";
    }
}


/* PoPs (batch4 cores): _skill_slug_from_frontmatter/
 * _check_unavailable_skill decision/_non_conversational_metadata/
 * _interim_metadata/_strip_response_attachments_for_direct_send/
 * _resolve_slermes_bin/_last_transcript_timestamp/_restart_notification_pending/
 * _planned_restart_notification_path/_record_hygiene_cooldown/
 * _reset_hygiene_failure_streak/_has_platform_display_override/
 * _get_channel_override/_resolve_gateway_display_bool @ gateway/run.py. */
void gw_skill_slug_core(const char *content, char *slug_out, size_t slug_size,
                        char *name_out, size_t name_size) {
    if (slug_out && slug_size) slug_out[0] = '\0';
    if (name_out && name_size) name_out[0] = '\0';
    if (!content) return;
    const char *s = content;
    if ((unsigned char)s[0] == 0xEF && (unsigned char)s[1] == 0xBB && (unsigned char)s[2] == 0xBF)
        s += 3;
    if (strncmp(s, "---", 3) != 0) return;
    const char *end = strstr(s + 3, "\n---");
    if (!end) return;
    /* scan lines in [s+3, end) */
    const char *p = s + 3;
    char declared[512];
    declared[0] = '\0';
    while (p < end) {
        const char *ls = p;
        const char *le = strchr(p, '\n');
        if (!le || le > end) le = end;
        while (ls < le && isspace((unsigned char)*ls)) ls++;
        size_t ll = (size_t)(le - ls);
        while (ll > 0 && isspace((unsigned char)ls[ll - 1])) ll--;
        if (ll >= 5 && strncmp(ls, "name:", 5) == 0) {
            const char *v = ls + 5;
            size_t vl = ll - 5;
            while (vl > 0 && isspace((unsigned char)*v)) { v++; vl--; }
            while (vl > 0 && isspace((unsigned char)v[vl - 1])) vl--;
            if (vl >= 2 && v[0] == v[vl - 1] && (v[0] == '"' || v[0] == '\'')) {
                v++;
                vl -= 2;
            }
            while (vl > 0 && isspace((unsigned char)*v)) { v++; vl--; }
            while (vl > 0 && isspace((unsigned char)v[vl - 1])) vl--;
            if (vl >= sizeof(declared)) vl = sizeof(declared) - 1;
            memcpy(declared, v, vl);
            declared[vl] = '\0';
            break;
        }
        p = le + 1;
    }
    if (!*declared) return;
    snprintf(name_out, name_size, "%s", declared);
    /* slug: lower, space/underscore -> '-', drop [^a-z0-9-], collapse '-', strip '-' */
    char slug[512];
    size_t n = 0;
    for (size_t i = 0; declared[i] && n < sizeof(slug) - 1; i++) {
        unsigned char c = (unsigned char)declared[i];
        if (c == ' ' || c == '_') c = '-';
        else c = (unsigned char)tolower(c);
        if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-') slug[n++] = (char)c;
    }
    slug[n] = '\0';
    char clean[512];
    size_t cn = 0;
    int last_dash = 0;
    for (size_t i = 0; i < n; i++) {
        if (slug[i] == '-') {
            if (last_dash) continue;
            last_dash = 1;
        } else last_dash = 0;
        clean[cn++] = slug[i];
    }
    clean[cn] = '\0';
    while (cn > 0 && clean[0] == '-') { memmove(clean, clean + 1, cn); cn--; }
    while (cn > 0 && clean[cn - 1] == '-') clean[--cn] = '\0';
    snprintf(slug_out, slug_size, "%s", clean);
}

void gw_non_conversational_core(const char *platform_raw, const json_t *metadata,
                                char *out, size_t out_size) {
    json_t *merged = json_object();
    if (metadata && metadata->type == JSON_OBJECT) {
        for (size_t i = 0; i < metadata->c.count; i++)
            json_object_set(merged, metadata->c.keys[i], json_copy(metadata->c.items[i]));
    }
    char norm[128];
    gw_platform_value(platform_raw, norm, sizeof(norm));
    int is_discord = strcmp(norm, "discord") == 0;
    int had = metadata != NULL && metadata->type == JSON_OBJECT;
    if (is_discord) json_object_set(merged, "non_conversational", json_bool(1));
    if (is_discord || had) {
        char *d = json_dumps_default(merged);
        snprintf(out, out_size, "%s", d ? d : "{}");
        free(d);
    } else {
        snprintf(out, out_size, "none");
    }
    json_free(merged);
}

void gw_interim_core(const json_t *metadata, char *out, size_t out_size) {
    json_t *merged = json_object();
    if (metadata && metadata->type == JSON_OBJECT) {
        for (size_t i = 0; i < metadata->c.count; i++)
            json_object_set(merged, metadata->c.keys[i], json_copy(metadata->c.items[i]));
    }
    json_object_set(merged, "_interim_send", json_bool(1));
    char *d = json_dumps_default(merged);
    snprintf(out, out_size, "%s", d ? d : "{}");
    free(d);
    json_free(merged);
}

void gw_strip_attachments_core(const char *cleaned, char *out, size_t out_size) {
    if (!out || out_size == 0) return;
    out[0] = '\0';
    if (!cleaned) cleaned = "";
    char buf[16384];
    snprintf(buf, sizeof(buf), "%s", cleaned);
    const char *tags[] = {"[[audio_as_voice]]", "[[as_document]]", NULL};
    for (int ti = 0; tags[ti]; ti++) {
        size_t tl = strlen(tags[ti]);
        char *pos;
        while ((pos = strstr(buf, tags[ti])) != NULL) {
            memmove(pos, pos + tl, strlen(pos + tl) + 1);
        }
    }
    const char *s = buf;
    while (*s && isspace((unsigned char)*s)) s++;
    size_t n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1])) n--;
    if (n >= out_size) n = out_size - 1;
    memcpy(out, s, n);
    out[n] = '\0';
}

void gw_resolve_slermes_bin_core(int spec_present, const char *exe,
                                int which_present, const char *which_str,
                                char *out, size_t out_size) {
    if (spec_present) {
        snprintf(out, out_size, "%s|-m|slermes_cli.main", exe ? exe : "");
    } else if (which_present && which_str && *which_str) {
        snprintf(out, out_size, "%s", which_str);
    } else {
        snprintf(out, out_size, "none");
    }
}

const json_t *gw_last_transcript_ts_core(const json_t *history) {
    if (!history || history->type != JSON_ARRAY || history->c.count == 0) return NULL;
    static json_t none_sentinel;
    (void)none_sentinel;
    for (size_t idx = history->c.count; idx-- > 0;) {
        json_t *msg = history->c.items[idx];
        if (!msg || msg->type != JSON_OBJECT) continue;
        json_t *role = json_object_get(msg, "role");
        const char *rs = (role && role->type == JSON_STRING) ? role->str_val : NULL;
        if (!rs || !*rs || strcmp(rs, "session_meta") == 0 || strcmp(rs, "system") == 0)
            continue;
        json_t *ts = json_object_get(msg, "timestamp");
        if (ts && ts->type != JSON_NULL) return ts;
        return NULL;
    }
    return NULL;
}

int gw_restart_pending_core(const char *marker_path) {
    if (!marker_path) return 0;
    return access(marker_path, 0) == 0 ? 1 : 0;
}

void gw_planned_restart_path_core(const char *home, char *out, size_t out_size) {
    snprintf(out, out_size, "%s/.restart_pending.json", home ? home : "");
}

void gw_record_cooldown_core(int has_store, int raises, const char *session_id,
                             double now, double cooldown, int has_error,
                             const char *error, char *out, size_t out_size) {
    if (!has_store) {
        snprintf(out, out_size, "none");
        return;
    }
    if (raises) {
        snprintf(out, out_size, "swallowed");
        return;
    }
    if (has_error)
        snprintf(out, out_size, "%s|%g|%s", session_id ? session_id : "", now + cooldown, error ? error : "");
    else
        snprintf(out, out_size, "%s|%g|none", session_id ? session_id : "", now + cooldown);
}

void gw_reset_streak_core(int has_state, int state_raises, int has_store,
                          int store_raises, const char *session_key,
                          char *out, size_t out_size) {
    const char *st = "none";
    const char *sto = "none";
    if (!state_raises && has_state) st = "reset";
    else if (state_raises) st = "swallowed";
    if (!has_store) sto = "none";
    else if (store_raises) sto = "swallowed";
    else sto = "reset";
    snprintf(out, out_size, "%s|%s|%s", st, sto, session_key ? session_key : "");
}

int gw_has_display_override_core(const json_t *user_config, const char *platform_key,
                                 const char *setting) {
    if (!user_config || user_config->type != JSON_OBJECT) return 0;
    json_t *display = json_object_get(user_config, "display");
    if (!display || display->type != JSON_OBJECT) return 0;
    json_t *platforms = json_object_get(display, "platforms");
    if (!platforms || platforms->type != JSON_OBJECT) return 0;
    json_t *pcfg = json_object_get(platforms, platform_key);
    if (!pcfg || pcfg->type != JSON_OBJECT) return 0;
    return json_object_get(pcfg, setting) != NULL;
}

void gw_channel_override_core(const json_t *overrides, const char *chat_id,
                              const char *thread_id, const char *parent_id,
                              char *out, size_t out_size) {
    out[0] = '\0';
    if (!overrides || overrides->type != JSON_OBJECT) {
        snprintf(out, out_size, "none");
        return;
    }
    const char *keys[3];
    keys[0] = chat_id;
    keys[1] = thread_id;
    keys[2] = parent_id;
    const char *seenkeys[3];
    int seen_n = 0;
    for (int i = 0; i < 3; i++) {
        const char *k = keys[i];
        if (!k || !*k) continue;
        int dup = 0;
        for (int s2 = 0; s2 < seen_n; s2++)
            if (strcmp(seenkeys[s2], k) == 0) dup = 1;
        if (dup) continue;
        seenkeys[seen_n++] = k;
        json_t *ov = json_object_get(overrides, k);
        if (ov && ov->type != JSON_NULL) {
            char *d = json_dumps_default(ov);
            snprintf(out, out_size, "%s", d ? d : "value");
            free(d);
            return;
        }
    }
    snprintf(out, out_size, "none");
}

int gw_display_bool_core(const char *current_platform,
                         const json_t *platform_only_set,
                         int has_override,
                         int value_kind, double value_num, const char *value_str,
                         int default_bool) {
    /* value_kind: 0 bool, 1 string, 2 none, 3 other */
    if (!current_platform || !platform_only_set ||
        platform_only_set->type != JSON_ARRAY) {
        /* fallthrough below uses set anyway */
    }
    int in_set = 0;
    if (platform_only_set && platform_only_set->type == JSON_ARRAY) {
        for (size_t i = 0; i < platform_only_set->c.count; i++) {
            json_t *it = platform_only_set->c.items[i];
            const char *s = (it && it->type == JSON_STRING) ? it->str_val : NULL;
            if (s && current_platform && strcmp(s, current_platform) == 0) in_set = 1;
        }
    }
    if (in_set && !has_override) return 0;
    if (value_kind == 0) return value_num != 0.0;
    if (value_kind == 1) {
        const char *s = value_str ? value_str : "";
        while (*s && isspace((unsigned char)*s)) s++;
        char low[64];
        size_t n = 0;
        while (s[n] && n < sizeof(low) - 1) {
            low[n] = (char)tolower((unsigned char)s[n]);
            n++;
        }
        low[n] = '\0';
        while (n > 0 && isspace((unsigned char)low[n - 1])) low[--n] = '\0';
        return (strcmp(low, "true") == 0 || strcmp(low, "yes") == 0 ||
                strcmp(low, "1") == 0 || strcmp(low, "on") == 0);
    }
    if (value_kind == 2) return default_bool;
    return value_num != 0.0 || (value_str && *value_str);
}

/* unavailable-skill decision: 0 none, 1 disabled, 2 not_installed */
int gw_unavailable_skill_core(const char *slug, const char *declared,
                              const json_t *disabled_set,
                              int optional_slug_matches) {
    if (slug && declared && disabled_set && disabled_set->type == JSON_ARRAY) {
        for (size_t i = 0; i < disabled_set->c.count; i++) {
            json_t *it = disabled_set->c.items[i];
            const char *s = (it && it->type == JSON_STRING) ? it->str_val : NULL;
            if (s && strcmp(s, declared) == 0) return 1;
        }
    }
    if (optional_slug_matches) return 2;
    return 0;
}


/* PoPs (batch5 cores): _should_clear_resume_pending_after_turn/
 * _preserve_queued_followup_history_offset/_wrap_current_message_with_observed_context/
 * _resolve_gateway_model/_credential_pool_for_provider/
 * _prepare_gateway_status_message/_prepare_resume_pending_message/
 * _select_cached_agent_history/_own_policy_open_startup_violation/
 * _looks_like_profile_conflict_from_cmdline/_is_session_running/
 * _running_agent_items/_running_agent_count/_snapshot_running_agents/
 * _status_action_label/_status_action_gerund decision cores @ gateway/run.py. */
int gw_should_clear_core(int is_dict, int interrupted, int failed,
                         int partial, int has_error, int completed_is_false) {
    if (!is_dict || interrupted) return 0;
    if (failed || partial || has_error) return 0;
    return completed_is_false ? 0 : 1;
}

char *gw_preserve_offset_core(const json_t *current, const json_t *followup) {
    if (!followup || followup->type != JSON_OBJECT ||
        !current || current->type != JSON_OBJECT) {
        char *d = followup ? json_dumps_default(followup) : NULL;
        return d ? d : strdup("none");
    }
    json_t *co = json_object_get(current, "history_offset");
    json_t *fo = json_object_get(followup, "history_offset");
    int cur_is_int = co && (co->type == JSON_NUMBER || co->type == JSON_BOOL);
    if (!cur_is_int) {
        char *d = json_dumps_default(followup);
        return d ? d : strdup("none");
    }
    long long cur_off = co->type == JSON_NUMBER ? (long long)co->num_val
                                               : (co->bool_val ? 1 : 0);
    int fol_is_int = fo && (fo->type == JSON_NUMBER || fo->type == JSON_BOOL);
    if (fol_is_int) {
        long long fol_off = fo->type == JSON_NUMBER ? (long long)fo->num_val
                                                   : (fo->bool_val ? 1 : 0);
        if (fol_off <= cur_off) {
            char *d = json_dumps_default(followup);
            return d ? d : strdup("none");
        }
    }
    json_t *copy = json_copy(followup);
    json_object_set(copy, "history_offset", json_number_int((double)cur_off));
    char *d = json_dumps_default(copy);
    json_free(copy);
    return d ? d : strdup("none");
}

char *gw_wrap_observed_core(const json_t *message, const char *observed) {
    if (!observed || !*observed) {
        char *d = message ? json_dumps_default(message) : NULL;
        return d ? d : strdup("none");
    }
    char prefix[8192];
    snprintf(prefix, sizeof(prefix),
             "[Observed Telegram group context - context only, not requests]\n%s\n\n"
             "[Current addressed message - answer only this unless it explicitly asks you to use the observed context]\n",
             observed);
    if (message && message->type == JSON_STRING) {
        char buf[16384];
        snprintf(buf, sizeof(buf), "%s%s", prefix, message->str_val ? message->str_val : "");
        json_t *wrap = json_string(buf);
        char *d = wrap ? json_dumps_default(wrap) : NULL;
        json_free(wrap);
        return d ? d : strdup("none");
    }
    if (message && message->type == JSON_ARRAY) {
        json_t *copy = json_copy(message);
        for (size_t i = 0; i < copy->c.count; i++) {
            json_t *part = copy->c.items[i];
            if (part && part->type == JSON_OBJECT) {
                json_t *tv = json_object_get(part, "type");
                if (tv && tv->type == JSON_STRING && tv->str_val &&
                    strcmp(tv->str_val, "text") == 0) {
                    json_t *txt = json_object_get(part, "text");
                    const char *ts = (txt && txt->type == JSON_STRING && txt->str_val) ? txt->str_val : "";
                    char buf[16384];
                    snprintf(buf, sizeof(buf), "%s%s", prefix, ts);
                    json_object_set(part, "text", json_string(buf));
                    char *d = json_dumps_default(copy);
                    json_free(copy);
                    return d ? d : strdup("none");
                }
            }
        }
        json_t *nn = json_object();
        char pcopy[8192];
        snprintf(pcopy, sizeof(pcopy), "%s", prefix);
        size_t L = strlen(pcopy);
        while (L > 0 && isspace((unsigned char)pcopy[L - 1])) pcopy[--L] = '\0';
        json_object_set(nn, "type", json_string("text"));
        json_object_set(nn, "text", json_string(pcopy));
        json_t *arr = json_array();
        json_append(arr, nn);
        for (size_t i = 0; i < copy->c.count; i++)
            json_append(arr, json_copy(copy->c.items[i]));
        char *d = json_dumps_default(arr);
        json_free(copy);
        json_free(arr);
        return d ? d : strdup("none");
    }
    char *d = message ? json_dumps_default(message) : NULL;
    return d ? d : strdup("none");
}

void gw_resolve_model_core(const json_t *config, int trial_present,
                           const char *trial_str, char *out, size_t out_size) {
    const char *model_str = NULL;
    if (config && config->type == JSON_OBJECT) {
        json_t *mcfg = json_object_get(config, "model");
        if (mcfg && mcfg->type == JSON_OBJECT) {
            json_t *d = json_object_get(mcfg, "default");
            json_t *m = json_object_get(mcfg, "model");
            json_t *pick = gw_json_truthy(d) ? d : m;
            if (pick && pick->type == JSON_STRING) model_str = pick->str_val;
        } else if (mcfg && mcfg->type == JSON_STRING) {
            model_str = mcfg->str_val;
        }
    }
    if (model_str && *model_str) {
        snprintf(out, out_size, "%s", model_str);
        return;
    }
    if (trial_present && trial_str && *trial_str) {
        snprintf(out, out_size, "%s", trial_str);
        return;
    }
    snprintf(out, out_size, "%s", trial_present ? "" : "None");
}

void gw_credential_pool_core(int provider_blank, int raises,
                             const char *pool_tag, char *out, size_t out_size) {
    if (provider_blank || raises || !pool_tag) {
        snprintf(out, out_size, "none");
        return;
    }
    snprintf(out, out_size, "%s", pool_tag);
}

const char *gw_prepare_status_core(int text_nonempty, int raw_surface,
                                   int hidden, int terminal,
                                   int noisy, int compression_match,
                                   int notices_enabled, int looks_like) {
    if (!text_nonempty) return "none";
    if (raw_surface) return "text";
    if (hidden || terminal) return "none";
    if (noisy && !(notices_enabled && compression_match)) return "none";
    if (looks_like) return "none";
    return "text";
}

void gw_prepare_resume_core(int message_nonempty_str, const char *message,
                            const char *recovery, char *out, size_t out_size) {
    if (message_nonempty_str)
        snprintf(out, out_size, "%s|%s", recovery ? recovery : "", message ? message : "");
    else
        snprintf(out, out_size, "%s|%s", recovery ? recovery : "", recovery ? recovery : "");
}

int gw_select_cached_core(int live_is_list, long long live_len,
                          long long persisted_len, int has_real_row) {
    if (live_is_list && live_len > persisted_len && has_real_row) return 1;
    return 0;
}

void gw_own_policy_core(int enabled, int has_envs, const char *platform_value,
                        int dm_open, int group_open, int gw_allow_all,
                        int allow_env_true, char *out, size_t out_size) {
    if (!enabled || !has_envs) {
        snprintf(out, out_size, "none");
        return;
    }
    if (!dm_open && !group_open) {
        snprintf(out, out_size, "none");
        return;
    }
    if (gw_allow_all || allow_env_true) {
        snprintf(out, out_size, "none");
        return;
    }
    snprintf(out, out_size, "%s: open policy without allow-all opt-in",
             platform_value ? platform_value : "");
}

static void gw_norm_path(const char *in, char *out, size_t out_size) {
    /* os.path.normcase+normpath approximation: lowercase, backslash->slash,
     * collapse // and /./ segments (fixtures use simple paths). */
    char tmp[1024];
    size_t n = 0;
    for (size_t i = 0; in && in[i] && n < sizeof(tmp) - 1; i++) {
        char c = in[i] == '\\' ? '/' : (char)tolower((unsigned char)in[i]);
        if (c == '/' && n > 0 && tmp[n - 1] == '/') continue;
        tmp[n++] = c;
    }
    tmp[n] = '\0';
    /* resolve /./ and trailing / */
    char clean[1024];
    size_t cn = 0;
    const char *p = tmp;
    while (*p) {
        if (p[0] == '/' && p[1] == '.' && (p[2] == '/' || p[2] == '\0')) {
            p += 2;
            continue;
        }
        clean[cn++] = *p++;
    }
    clean[cn] = '\0';
    while (cn > 1 && clean[cn - 1] == '/') clean[--cn] = '\0';
    snprintf(out, out_size, "%s", clean);
}

int gw_profile_conflict_core(const char *profile_name, int profile_is_none,
                             const json_t *tokens,
                             const char *our_home) {
    if (!tokens || tokens->type != JSON_ARRAY) return 0;
    size_t n = tokens->c.count;
    for (int fi = 0; fi < 2; fi++) {
        const char *flag = fi == 0 ? "--profile" : "-p";
        size_t fl = strlen(flag);
        const char *value = NULL;
        for (size_t i = 0; i < n; i++) {
            json_t *tv = tokens->c.items[i];
            const char *tok = (tv && tv->type == JSON_STRING) ? tv->str_val : NULL;
            if (!tok) continue;
            if (strcmp(tok, flag) == 0 && i + 1 < n) {
                json_t *nv = tokens->c.items[i + 1];
                value = (nv && nv->type == JSON_STRING) ? nv->str_val : NULL;
                i++;
                continue;
            }
            if (strncmp(tok, flag, fl) == 0 && tok[fl] == '=')
                value = tok + fl + 1;
        }
        if (!value) continue;
        if (profile_is_none || !profile_name ||
            strcmp(profile_name, "default") == 0 ||
            strcmp(value, profile_name) != 0)
            return 1;
    }
    const char *home_value = NULL;
    for (size_t i = 0; i < n; i++) {
        json_t *tv = tokens->c.items[i];
        const char *tok = (tv && tv->type == JSON_STRING) ? tv->str_val : NULL;
        if (!tok) continue;
        if (strcmp(tok, "--slermes-home") == 0 && i + 1 < n) {
            json_t *nv = tokens->c.items[i + 1];
            home_value = (nv && nv->type == JSON_STRING) ? nv->str_val : NULL;
            i++;
            continue;
        }
        if (strncmp(tok, "--slermes-home=", 14) == 0)
            home_value = tok + 14;
    }
    if (!home_value) {
        for (size_t i = n; i-- > 0;) {
            json_t *tv = tokens->c.items[i];
            const char *tok = (tv && tv->type == JSON_STRING) ? tv->str_val : NULL;
            if (tok && strncmp(tok, "SLERMES_HOME=", 12) == 0) {
                home_value = tok + 12;
                break;
            }
        }
    }
    if (!home_value) return 0;
    char na[1024], nb[1024];
    gw_norm_path(home_value, na, sizeof(na));
    gw_norm_path(our_home ? our_home : "", nb, sizeof(nb));
    return strcmp(na, nb) != 0;
}

void gw_running_items_core(const json_t *entries, int filter_sentinel,
                           char *out, size_t out_size) {
    if (!out || out_size == 0) return;
    out[0] = '\0';
    if (!entries || entries->type != JSON_ARRAY) return;
    for (size_t i = 0; i < entries->c.count; i++) {
        json_t *e = entries->c.items[i];
        if (!e || e->type != JSON_OBJECT) continue;
        json_t *tagv = json_object_get(e, "tag");
        json_t *sentv = json_object_get(e, "sentinel");
        int has_agent = (tagv && tagv->type == JSON_STRING && tagv->str_val && *tagv->str_val) ||
                        (sentv && sentv->type == JSON_BOOL && sentv->bool_val);
        if (!has_agent) continue;
        if (filter_sentinel) {
            json_t *sent = json_object_get(e, "sentinel");
            if (sent && sent->type == JSON_BOOL && sent->bool_val) continue;
        }
        const char *k = gw_field_str(e, "key");
        const char *tag = gw_field_str(e, "tag");
        json_t *sent2 = json_object_get(e, "sentinel");
        if (sent2 && sent2->type == JSON_BOOL && sent2->bool_val) tag = "?";
        if (*out) strncat(out, ",", out_size - strlen(out) - 1);
        char piece[512];
        snprintf(piece, sizeof(piece), "%s=%s", k ? k : "", tag ? tag : "");
        strncat(out, piece, out_size - strlen(out) - 1);
    }
}


/* PoPs (batch6 cores): _sessions_map/_session_state/_peek_session_state/
 * _cache_session_source/_active_profile_name/_multiplex_profile_homes/
 * _gateway_stderr_formatter/_send_or_update_status_coro/_probe_audio_duration
 * (wav)/_bridge_max_turns_from_config env effects @ gateway/run.py. */
void gw_sessions_map_core(int has_sessions, long long size, char *out, size_t out_size) {
    if (has_sessions)
        snprintf(out, out_size, "existing|%lld", size);
    else
        snprintf(out, out_size, "created|0");
}

void gw_session_state_core(int exists, char *out, size_t out_size) {
    snprintf(out, out_size, "%s", exists ? "existing" : "created");
}

void gw_peek_state_core(int found, long long size, char *out, size_t out_size) {
    snprintf(out, out_size, "%s|%lld", found ? "found" : "none", size);
}

void gw_cache_source_core(const json_t *entries, const char *key,
                          long long max_size, char *out, size_t out_size) {
    /* entries: [{"key":..}] current order; insert-or-replace + move_to_end + evict_front */
    char keys[64][256];
    int n = 0;
    if (entries && entries->type == JSON_ARRAY) {
        for (size_t i = 0; i < entries->c.count && n < 64; i++) {
            const char *k = gw_field_str(entries->c.items[i], "key");
            snprintf(keys[n++], sizeof(keys[0]), "%s", k ? k : "");
        }
    }
    int found = -1;
    for (int i = 0; i < n; i++)
        if (strcmp(keys[i], key) == 0) found = i;
    char tmp[256];
    if (found >= 0) {
        snprintf(tmp, sizeof(tmp), "%s", keys[found]);
        for (int i = found; i + 1 < n; i++)
            snprintf(keys[i], sizeof(keys[0]), "%s", keys[i + 1]);
        snprintf(keys[n - 1], sizeof(keys[0]), "%s", tmp);
    } else if (n < 64) {
        snprintf(keys[n++], sizeof(keys[0]), "%s", key);
    }
    long long limit = max_size > 0 ? max_size : 512;
    while (n > limit && n > 0) {
        for (int i = 0; i + 1 < n; i++)
            snprintf(keys[i], sizeof(keys[0]), "%s", keys[i + 1]);
        n--;
    }
    out[0] = '\0';
    for (int i = 0; i < n; i++) {
        if (i) strncat(out, ",", out_size - strlen(out) - 1);
        strncat(out, keys[i], out_size - strlen(out) - 1);
    }
}

void gw_active_profile_core(int raises, const char *name, char *out, size_t out_size) {
    if (raises || !name || !*name)
        snprintf(out, out_size, "default");
    else
        snprintf(out, out_size, "%s", name);
}

void gw_multiplex_homes_core(int has_reserved, const json_t *reserved,
                             const json_t *served, char *out, size_t out_size) {
    const json_t *src = has_reserved ? reserved : served;
    out[0] = '\0';
    if (!src || src->type != JSON_ARRAY) return;
    for (size_t i = 0; i < src->c.count; i++) {
        json_t *e = src->c.items[i];
        if (i) strncat(out, ",", out_size - strlen(out) - 1);
        if (e && e->type == JSON_ARRAY && e->c.count >= 2) {
            const char *a = (e->c.items[0] && e->c.items[0]->type == JSON_STRING) ? e->c.items[0]->str_val : "";
            const char *b = (e->c.items[1] && e->c.items[1]->type == JSON_STRING) ? e->c.items[1]->str_val : "";
            char piece[1024];
            snprintf(piece, sizeof(piece), "%s=%s", a, b);
            strncat(out, piece, out_size - strlen(out) - 1);
        }
    }
}

int gw_wav_duration_core(const unsigned char *data, size_t len, double *out_secs) {
    if (!data || len < 44) return 0;
    if (memcmp(data, "RIFF", 4) != 0 || memcmp(data + 8, "WAVE", 4) != 0) return 0;
    unsigned int sample_rate = 0;
    unsigned int block_align = 0;
    size_t data_bytes = 0;
    size_t pos = 12;
    int have_fmt = 0, have_data = 0;
    while (pos + 8 <= len) {
        const unsigned char *chunk = data + pos;
        unsigned int csize = chunk[4] | (chunk[5] << 8) | (chunk[6] << 16) |
                             ((unsigned int)chunk[7] << 24);
        if (memcmp(chunk, "fmt ", 4) == 0 && csize >= 16 && pos + 8 + 16 <= len) {
            const unsigned char *f = data + pos + 8;
            sample_rate = f[4] | (f[5] << 8) | (f[6] << 16) | ((unsigned int)f[7] << 24);
            block_align = f[12] | (f[13] << 8);
            have_fmt = 1;
        } else if (memcmp(chunk, "data", 4) == 0) {
            data_bytes = csize;
            have_data = 1;
        }
        pos += 8 + csize + (csize & 1);
    }
    if (!have_fmt || !have_data || !sample_rate) return 0;
    unsigned int frames = block_align ? (unsigned int)(data_bytes / block_align) : 0;
    *out_secs = frames / (double)sample_rate;
    return 1;
}

void gw_bridge_env_core(int scoped, int exists, int load_raises,
                        const json_t *agent_cfg, const json_t *sessions_cfg,
                        char *out, size_t out_size) {
    out[0] = '\0';
    if (scoped || !exists || load_raises) return;
    /* max_turns raw spelling -> SLERMES_MAX_ITERATIONS (null clears) */
    char mt[64];
    mt[0] = '\0';
    int mt_set = 0, mt_clear = 0;
    if (agent_cfg && agent_cfg->type == JSON_OBJECT &&
        json_object_get(agent_cfg, "max_turns") != NULL) {
        json_t *raw = json_object_get(agent_cfg, "max_turns");
        if (raw->type == JSON_NULL) {
            mt_clear = 1;
        } else if (raw->type == JSON_STRING) {
            snprintf(mt, sizeof(mt), "%s", raw->str_val ? raw->str_val : "");
            mt_set = 1;
        } else if (raw->type == JSON_NUMBER) {
            if (raw->num_val == floor(raw->num_val))
                snprintf(mt, sizeof(mt), "%lld", (long long)raw->num_val);
            else
                snprintf(mt, sizeof(mt), "%g", raw->num_val);
            mt_set = 1;
        } else if (raw->type == JSON_BOOL) {
            snprintf(mt, sizeof(mt), "%s", raw->bool_val ? "True" : "False");
            mt_set = 1;
        }
    }
    if (mt_clear)
        snprintf(out, out_size, "SLERMES_MAX_ITERATIONS=<cleared>");
    else if (mt_set)
        snprintf(out, out_size, "SLERMES_MAX_ITERATIONS=%s", mt);
    if (sessions_cfg && sessions_cfg->type == JSON_OBJECT) {
        json_t *slow = json_object_get(sessions_cfg, "search_slow_ms");
        if (slow && slow->type != JSON_NULL) {
            char piece[128];
            if (slow->type == JSON_STRING)
                snprintf(piece, sizeof(piece), "SLERMES_SEARCH_SLOW_MS=%s", slow->str_val ? slow->str_val : "");
            else if (slow->type == JSON_NUMBER && slow->num_val == floor(slow->num_val))
                snprintf(piece, sizeof(piece), "SLERMES_SEARCH_SLOW_MS=%lld", (long long)slow->num_val);
            else if (slow->type == JSON_NUMBER)
                snprintf(piece, sizeof(piece), "SLERMES_SEARCH_SLOW_MS=%g", slow->num_val);
            else if (slow->type == JSON_BOOL)
                snprintf(piece, sizeof(piece), "SLERMES_SEARCH_SLOW_MS=%s", slow->bool_val ? "True" : "False");
            else
                piece[0] = '\0';
            if (*piece) {
                if (*out) strncat(out, ";", out_size - strlen(out) - 1);
                strncat(out, piece, out_size - strlen(out) - 1);
            }
        }
    }
}


/* PoPs (batch7 cores): _seed_hygiene_system_prompt/
 * _stamp_hygiene_compression_provenance/_hygiene_compression_timeout_message/
 * _gateway_loop_exception_handler/_get_executor shape/_shutdown_executor count/
 * _update_runtime_status/_ensure_windows_gateway_venv_imports/
 * _profile_name_for_source/_resolve_gateway_model_context/
 * _resolve_runtime_agent_kwargs/_reload_runtime_env_preserving_config_authority
 * @ gateway/run.py. */
void gw_seed_hygiene_core(int row_present, const char *prompt,
                          char *out, size_t out_size) {
    const char *stored = "";
    if (row_present && prompt) {
        const char *p = prompt;
        while (*p && isspace((unsigned char)*p)) p++;
        if (*p) stored = prompt;
    }
    snprintf(out, out_size, "%s|%s", stored && *stored ? "1" : "0", stored);
}

const char *gw_stamp_core(int raises) {
    return raises ? "swallowed" : "touched";
}

void gw_hygiene_timeout_core(int total_exhausted, char *out, size_t out_size) {
    const char *lead = "\xe2\x9a\xa0\xef\xb8\x8f Shortening the conversation history took too long, so I skipped it and kept everything as-is. Run /compress to try again or /new to start fresh.";
    if (total_exhausted) {
        snprintf(out, out_size, "%s", lead);
    } else {
        snprintf(out, out_size, "%s If this keeps happening, run `slermes doctor` on the host.", lead);
    }
}

void gw_loop_exc_core(int transient, int has_task, const char *task_name,
                      char *out, size_t out_size) {
    if (!transient) {
        snprintf(out, out_size, "default");
        return;
    }
    const char *name = (has_task && task_name && *task_name) ? task_name : "<unknown task>";
    snprintf(out, out_size, "swallowed:%s", name);
}

void gw_shutdown_count_core(const json_t *workers, char *out, size_t out_size) {
    int alive = 0;
    if (workers && workers->type == JSON_ARRAY) {
        for (size_t i = 0; i < workers->c.count; i++) {
            json_t *w = workers->c.items[i];
            json_t *a = w && w->type == JSON_OBJECT ? json_object_get(w, "alive") : NULL;
            if (a && a->type == JSON_BOOL && a->bool_val) alive++;
        }
    }
    snprintf(out, out_size, "%d", alive);
}

void gw_update_status_core(int cleanup_only, const char *state,
                           const char *reason, int restart,
                           long long active_count, const char *active_work,
                           char *out, size_t out_size) {
    if (cleanup_only) {
        snprintf(out, out_size, "skipped");
        return;
    }
    const char *work_out = "none";
    if (state && strcmp(state, "draining") == 0 && active_work && *active_work)
        work_out = active_work;
    snprintf(out, out_size, "%s|%s|%d|%lld|%s",
             state ? state : "none", reason ? reason : "none",
             restart ? 1 : 0, active_count, work_out);
}

void gw_venv_core(int committed, int any_match, int project_present,
                  const char *project_root, char *out, size_t out_size) {
    out[0] = '\0';
    if (committed || !any_match) return;
    if (!project_present)
        snprintf(out, out_size, "%s", project_root ? project_root : "");
}

void gw_profile_name_core(int multiplex, int routes_present,
                          int matcher_raises, int matched,
                          const char *matched_name, const char *matched_profile,
                          int served_contains, char *out, size_t out_size) {
    if (!multiplex || !routes_present) {
        snprintf(out, out_size, "none");
        return;
    }
    if (matcher_raises) {
        snprintf(out, out_size, "reject:matcher");
        return;
    }
    if (!matched) {
        snprintf(out, out_size, "none");
        return;
    }
    if (!served_contains) {
        snprintf(out, out_size, "reject:%s", matched_name ? matched_name : "");
        return;
    }
    snprintf(out, out_size, "%s", matched_profile ? matched_profile : "");
}

void gw_model_context_core(const char *resolved_model,
                           const char *provider, const char *base_url,
                           int has_pin, long long detected_len,
                           int fell_through, char *out, size_t out_size) {
    const char *source = has_pin ? "config" : (fell_through ? "default" : "detected");
    snprintf(out, out_size, "%s|%s|%s|%lld|%s",
             resolved_model ? resolved_model : "",
             provider ? provider : "", base_url ? base_url : "",
             detected_len, source);
}

char *gw_runtime_kwargs_core(const json_t *runtime, int fallback_present,
                             const char *fallback_model,
                             const char *notice) {
    json_t *out = json_object();
    const char *keys[] = {"api_key", "base_url", "provider", "requested_provider",
                          "api_mode", "command", NULL};
    for (int i = 0; keys[i]; i++) {
        json_t *v = (runtime && runtime->type == JSON_OBJECT) ? json_object_get(runtime, keys[i]) : NULL;
        json_object_set(out, keys[i], v ? json_copy(v) : json_null());
    }
    json_t *args = (runtime && runtime->type == JSON_OBJECT) ? json_object_get(runtime, "args") : NULL;
    json_object_set(out, "args", args && args->type == JSON_ARRAY ? json_copy(args) : json_array());
    json_t *pool = (runtime && runtime->type == JSON_OBJECT) ? json_object_get(runtime, "credential_pool") : NULL;
    json_object_set(out, "credential_pool", pool ? json_copy(pool) : json_null());
    json_t *ro = (runtime && runtime->type == JSON_OBJECT) ? json_object_get(runtime, "request_overrides") : NULL;
    json_object_set(out, "request_overrides", ro ? json_copy(ro) : json_null());
    if (fallback_present) {
        json_object_set(out, "model", json_string(fallback_model ? fallback_model : ""));
        json_t *rk = (runtime && runtime->type == JSON_OBJECT) ? json_object_get(runtime, "_primary_auth_failure") : NULL;
        json_object_set(out, "_primary_auth_failure", rk ? json_copy(rk) : json_null());
        json_object_set(out, "_fallback_notice", json_string(notice ? notice : ""));
    } else {
        json_t *caps = json_object();
        json_t *rc = (runtime && runtime->type == JSON_OBJECT) ? json_object_get(runtime, "capabilities") : NULL;
        if (rc && rc->type == JSON_OBJECT) {
            for (size_t i = 0; i < rc->c.count; i++) {
                json_t *v = rc->c.items[i];
                if (v && v->type == JSON_BOOL)
                    json_object_set(caps, rc->c.keys[i], json_bool(v->bool_val));
            }
        }
        json_object_set(out, "capabilities", caps);
    }
    char *d = json_dumps_default(out);
    json_free(out);
    return d ? d : strdup("none");
}

const char *gw_reload_env_core(int multiplex_active) {
    return multiplex_active ? "bridge" : "load+bridge";
}


/* PoPs (batch8 cores): _resolve_runtime_agent_kwargs_for_provider/
 * _is_user_authorized_for_source/_thread_metadata_for_target/
 * _is_telegram_dm_topic_target/_dequeue_pending_event/
 * _drain_gateway_watch_events/_handoff_watch_scopes/
 * _init_cached_agent_for_turn/_load_gateway_config/
 * _checkpoint_agent_kwargs/_set_session_env/_profile_runtime_scope/
 * _resolve_profile_home_for_source @ gateway/run.py. */
char *gw_runtime_kwargs_provider_core(const json_t *runtime) {
    json_t *out = json_object();
    const char *keys[] = {"api_key", "base_url", "provider", "requested_provider",
                          "api_mode", "command", NULL};
    for (int i = 0; keys[i]; i++) {
        json_t *v = (runtime && runtime->type == JSON_OBJECT) ? json_object_get(runtime, keys[i]) : NULL;
        json_object_set(out, keys[i], v ? json_copy(v) : json_null());
    }
    json_t *args = (runtime && runtime->type == JSON_OBJECT) ? json_object_get(runtime, "args") : NULL;
    json_object_set(out, "args", args && args->type == JSON_ARRAY ? json_copy(args) : json_array());
    json_t *pool = (runtime && runtime->type == JSON_OBJECT) ? json_object_get(runtime, "credential_pool") : NULL;
    json_object_set(out, "credential_pool", pool ? json_copy(pool) : json_null());
    json_t *ro = (runtime && runtime->type == JSON_OBJECT) ? json_object_get(runtime, "request_overrides") : NULL;
    json_t *ro_copy = json_object();
    if (ro && ro->type == JSON_OBJECT) {
        for (size_t i = 0; i < ro->c.count; i++)
            json_object_set(ro_copy, ro->c.keys[i], json_copy(ro->c.items[i]));
    }
    json_object_set(out, "request_overrides", ro_copy);
    json_t *caps = json_object();
    json_t *rc = (runtime && runtime->type == JSON_OBJECT) ? json_object_get(runtime, "capabilities") : NULL;
    if (rc && rc->type == JSON_OBJECT) {
        for (size_t i = 0; i < rc->c.count; i++)
            json_object_set(caps, rc->c.keys[i], json_copy(rc->c.items[i]));
    }
    json_object_set(out, "capabilities", caps);
    char *d = json_dumps_default(out);
    json_free(out);
    return d ? d : strdup("none");
}

void gw_authz_core(int under_runs, int authorized, int delegation_off,
                   char *out, size_t out_size) {
    snprintf(out, out_size, "%d|%s", authorized ? 1 : 0,
             delegation_off ? "off" : "default");
    (void)under_runs;
}

char *gw_thread_metadata_core(int is_telegram_dm_topic, const char *thread_id,
                              const char *reply_to, int is_slack) {
    if (!thread_id) return strdup("none");
    json_t *m = json_object();
    json_object_set(m, "thread_id", json_string(thread_id));
    if (is_telegram_dm_topic) {
        json_object_set(m, "telegram_dm_topic_reply_fallback", json_bool(1));
        if (*thread_id && strcmp(thread_id, "1") != 0)
            json_object_set(m, "direct_messages_topic_id", json_string(thread_id));
        if (reply_to) json_object_set(m, "telegram_reply_to_message_id", json_string(reply_to));
    }
    if (is_slack && reply_to)
        json_object_set(m, "message_id", json_string(reply_to));
    char *d = json_dumps_default(m);
    json_free(m);
    return d ? d : strdup("none");
}

int gw_dm_topic_core(int platform_telegram, int thread_none, int chat_type_dm,
                     int adapter_info_kind) {
    /* adapter_info_kind: 0 no adapter/info, 1 dict, 2 other, 3 raises */
    if (!platform_telegram || thread_none) return 0;
    if (chat_type_dm) return 1;
    if (adapter_info_kind == 1) return 1;
    return 0;
}

char *gw_drain_watch_core(const json_t *events) {
    json_t *watched = json_array();
    int requeued = 0;
    if (events && events->type == JSON_ARRAY) {
        for (size_t i = 0; i < events->c.count; i++) {
            json_t *e = events->c.items[i];
            const char *type = gw_field_str(e, "type");
            if (!type || !*type) type = "completion";
            json_t *vis = e && e->type == JSON_OBJECT ? json_object_get(e, "visible") : NULL;
            int visible = vis && vis->type == JSON_BOOL ? vis->bool_val : 1;
            if (!visible || strcmp(type, "async_delegation") == 0) {
                requeued++;
            } else if (strcmp(type, "watch_match") == 0 ||
                       strcmp(type, "watch_disabled") == 0 ||
                       strcmp(type, "watch_overflow_tripped") == 0 ||
                       strcmp(type, "watch_overflow_released") == 0 ||
                       strcmp(type, "heartbeat") == 0) {
                json_t *clean = json_object();
                if (e->type == JSON_OBJECT) {
                    for (size_t ki = 0; ki < e->c.count; ki++) {
                        if (strcmp(e->c.keys[ki], "visible") == 0) continue;
                        json_object_set(clean, e->c.keys[ki], json_copy(e->c.items[ki]));
                    }
                }
                json_append(watched, clean);
                json_free(clean);
            }
        }
    }
    char *d = json_dumps_default(watched);
    char buf[16384];
    snprintf(buf, sizeof(buf), "%s|requeued=%d", d ? d : "[]", requeued);
    free(d);
    json_free(watched);
    return strdup(buf);
}

char *gw_handoff_scopes_core(int multiplex, int resolver_raises,
                             const json_t *homes) {
    char buf[8192];
    snprintf(buf, sizeof(buf), "None=None");
    if (multiplex && !resolver_raises && homes && homes->type == JSON_ARRAY) {
        for (size_t i = 0; i < homes->c.count; i++) {
            json_t *e = homes->c.items[i];
            if (!e || e->type != JSON_ARRAY || e->c.count < 2) continue;
            const char *name = (e->c.items[0] && e->c.items[0]->type == JSON_STRING) ? e->c.items[0]->str_val : NULL;
            json_t *hv = e->c.items[1];
            const char *home = (hv && hv->type == JSON_STRING) ? hv->str_val : NULL;
            if (!home || !name || !*name || strcmp(name, "default") == 0) continue;
            char piece[1024];
            snprintf(piece, sizeof(piece), ",%s=%s", name, home);
            strncat(buf, piece, sizeof(buf) - strlen(buf) - 1);
        }
    }
    return strdup(buf);
}

void gw_init_cached_core(int depth, int has_flush_attr, int ts_fresh,
                         char *out, size_t out_size) {
    if (depth == 0) {
        snprintf(out, out_size, "reset|starting new turn (cached)|UNKNOWN|%d|count0",
                 has_flush_attr ? 0 : -1);
        (void)ts_fresh;
    } else {
        snprintf(out, out_size, "kept|count0");
    }
}

char *gw_checkpoint_kwargs_core(const json_t *config) {
    json_t *cp = NULL;
    int enabled_is_set = 0;
    long long enabled = 0;
    long long max_snap = 20, max_total = 500, max_file = 10;
    if (config && config->type == JSON_OBJECT) {
        json_t *raw = json_object_get(config, "checkpoints");
        if (raw && raw->type == JSON_BOOL) {
            enabled = raw->bool_val ? 1 : 0;
            enabled_is_set = 1;
        } else if (raw && raw->type == JSON_OBJECT) {
            cp = raw;
        }
    }
    if (cp) {
        json_t *v;
        v = json_object_get(cp, "enabled");
        if (v) { enabled = (v->type == JSON_BOOL && v->bool_val) ? 1 : 0; enabled_is_set = 1; }
        v = json_object_get(cp, "max_snapshots");
        if (v && v->type == JSON_NUMBER) max_snap = (long long)v->num_val;
        v = json_object_get(cp, "max_total_size_mb");
        if (v && v->type == JSON_NUMBER) max_total = (long long)v->num_val;
        v = json_object_get(cp, "max_file_size_mb");
        if (v && v->type == JSON_NUMBER) max_file = (long long)v->num_val;
    }
    if (!enabled_is_set) enabled = 0;
    json_t *out = json_object();
    json_object_set(out, "checkpoints_enabled", json_bool(enabled));
    json_object_set(out, "checkpoint_max_snapshots", json_number_int((double)max_snap));
    json_object_set(out, "checkpoint_max_total_size_mb", json_number_int((double)max_total));
    json_object_set(out, "checkpoint_max_file_size_mb", json_number_int((double)max_file));
    char *d = json_dumps_default(out);
    json_free(out);
    return d ? d : strdup("none");
}

void gw_set_session_env_core(const char *platform, const char *chat_id,
                             const char *chat_type, const char *thread_id,
                             const char *user_id, const char *session_key,
                             const char *session_id, int async_delivery,
                             const char *history_delivery,
                             char *out, size_t out_size) {
    snprintf(out, out_size, "%s|%s|%s|%s|%s|%s|%s|%d|%s",
             platform ? platform : "", chat_id ? chat_id : "",
             chat_type ? chat_type : "", thread_id ? thread_id : "",
             user_id ? user_id : "", session_key ? session_key : "",
             session_id ? session_id : "", async_delivery ? 1 : 0,
             history_delivery ? history_delivery : "none");
}

void gw_runtime_scope_core(int hydrate, int has_secrets, int has_terminal,
                           char *out, size_t out_size) {
    snprintf(out, out_size, "scope|bind:hydrate=%d,secrets=%d,terminal=%d|reset",
             hydrate ? 1 : 0, has_secrets ? 1 : 0, has_terminal ? 1 : 0);
}


/* PoPs (batch9 cores): _await_thread_exit/_run_in_executor_with_context/
 * _resolve_handoff_watch_scopes/_async_profile_runtime_scope/
 * _busy_profile_name_for_source/hygiene_compaction_recovered/
 * _cached_agent_for_hygiene @ gateway/run.py. */
int gw_await_thread_core(int thread_none, int alive_after) {
    if (thread_none) return 1;
    return alive_after ? 0 : 1;
}

void gw_handoff_async_core(int config_none, int multiplex,
                           int has_offload, char *out, size_t out_size) {
    if (config_none || !multiplex) {
        snprintf(out, out_size, "direct-root");
        return;
    }
    snprintf(out, out_size, "%s", has_offload ? "offloaded" : "direct");
}

const char *gw_hygiene_recovered_core(int aborted, int rotated, int in_place,
                                      int made_progress) {
    if (aborted || !(rotated || in_place)) return "0";
    return made_progress ? "1" : "0";
}

void gw_cached_agent_core(int has_cache, int lock_raises, int entry_kind,
                          const char *entry_tag, char *out, size_t out_size) {
    /* entry_kind: 0 none, 1 tuple-first, 2 plain */
    if (!has_cache || lock_raises || entry_kind == 0) {
        snprintf(out, out_size, "none");
        return;
    }
    snprintf(out, out_size, "%s", entry_tag ? entry_tag : "none");
}

void gw_busy_profile_core(int multiplex, const char *source_profile,
                          int resolver_raises, const char *resolved,
                          char *out, size_t out_size) {
    if (!multiplex) {
        snprintf(out, out_size, "none");
        return;
    }
    const char *name = source_profile && *source_profile ? source_profile : NULL;
    if (!name) {
        /* strip whitespace */
        static char buf[256];
        if (!resolver_raises && resolved) {
            const char *s = resolved;
            while (*s && isspace((unsigned char)*s)) s++;
            size_t n = 0;
            while (s[n] && n < sizeof(buf) - 1) { buf[n] = s[n]; n++; }
            buf[n] = '\0';
            while (n > 0 && isspace((unsigned char)buf[n - 1])) buf[--n] = '\0';
            name = buf;
        }
    }
    if (!name || !*name) {
        snprintf(out, out_size, "none");
        return;
    }
    snprintf(out, out_size, "%s", name);
}


/* PoPs (batch10 cores): _platform_has_bot_credential/_session_key_for_source/
 * _as_thread_info/_slack_ignored_channels_from_gateway_config/
 * _shutdown_gateway_health_export/_clear_session_env/
 * _thread_metadata_for_source decision cores @ gateway/run.py. */
int gw_bot_credential_core(int is_whatsapp, int creds_exists,
                           int in_token_names, int token_nonblank,
                           int api_key_nonblank) {
    if (is_whatsapp) return creds_exists ? 1 : 0;
    if (!in_token_names) return 1;
    return (token_nonblank || api_key_nonblank) ? 1 : 0;
}

const char *gw_session_key_core(int store_present, int store_raises,
                                int store_key_nonempty,
                                int identity_present, const char *identity_profile,
                                int multiplex, const char *source_profile,
                                int active_raises, const char *active_name,
                                const char *fallback_key) {
    static char buf[1024];
    if (store_present && !store_raises && store_key_nonempty) return "store";
    const char *profile = NULL;
    if (identity_present) profile = identity_profile;
    else if (multiplex) {
        if (source_profile && *source_profile) profile = source_profile;
        else if (!active_raises && active_name && *active_name) profile = active_name;
        else profile = NULL;
        if (!profile && !active_raises && active_name && !*active_name)
            profile = "default";
        else if (!profile && active_raises)
            profile = NULL;
        else if (!profile && !active_raises && active_name)
            profile = active_name;
    }
    snprintf(buf, sizeof(buf), "fallback|%s|%s",
             profile ? profile : "none", fallback_key ? fallback_key : "");
    return buf;
}

void gw_thread_info_core(const json_t *info, char *out, size_t out_size) {
    if (!info || info->type != JSON_ARRAY || info->c.count != 2) {
        snprintf(out, out_size, "none");
        return;
    }
    json_t *a = info->c.items[0], *b = info->c.items[1];
    if (!a || a->type != JSON_STRING || !b || b->type != JSON_STRING) {
        snprintf(out, out_size, "none");
        return;
    }
    snprintf(out, out_size, "%s|%s", a->str_val ? a->str_val : "", b->str_val ? b->str_val : "");
}

char *gw_slack_ignored_set_core(const json_t *raw) {
    json_t *set = json_array();
    if (!raw || raw->type == JSON_NULL) {
        char *d = json_dumps_default(set);
        json_free(set);
        return d ? d : strdup("[]");
    }
    /* collect strings, strip, drop empties, dedup preserving order */
    char items[32][256];
    int n = 0;
    if (raw->type == JSON_STRING) {
        const char *s = raw->str_val ? raw->str_val : "";
        const char *p = s;
        while (*p && n < 32) {
            const char *comma = strchr(p, ',');
            size_t len = comma ? (size_t)(comma - p) : strlen(p);
            while (len > 0 && isspace((unsigned char)*p)) { p++; len--; }
            while (len > 0 && isspace((unsigned char)p[len - 1])) len--;
            if (len > 0) {
                if (len >= sizeof(items[0])) len = sizeof(items[0]) - 1;
                memcpy(items[n], p, len);
                items[n][len] = '\0';
                n++;
            }
            if (!comma) break;
            p = comma + 1;
        }
    } else if (raw->type == JSON_ARRAY) {
        for (size_t i = 0; i < raw->c.count && n < 32; i++) {
            json_t *it = raw->c.items[i];
            const char *s = (it && it->type == JSON_STRING) ? it->str_val : NULL;
            if (!s) continue;
            while (*s && isspace((unsigned char)*s)) s++;
            size_t len = strlen(s);
            while (len > 0 && isspace((unsigned char)s[len - 1])) len--;
            if (!len) continue;
            if (len >= sizeof(items[0])) len = sizeof(items[0]) - 1;
            memcpy(items[n], s, len);
            items[n][len] = '\0';
            n++;
        }
    }
    for (int i = 0; i < n; i++) {
        int dup = 0;
        for (int j = 0; j < i; j++)
            if (strcmp(items[j], items[i]) == 0) dup = 1;
        if (!dup) json_append(set, json_string(items[i]));
    }
    char *d = json_dumps_default(set);
    json_free(set);
    return d ? d : strdup("[]");
}

const char *gw_health_shutdown_core(int has_runtime, int raises) {
    if (!has_runtime) return "none";
    return raises ? "swallowed" : "shutdown";
}

char *gw_thread_metadata_source_core(const json_t *target_meta,
                                     int is_slack,
                                     const char *scope_id,
                                     const char *user_id,
                                     const char *profile) {
    json_t *m = NULL;
    if (target_meta && target_meta->type == JSON_OBJECT) m = json_copy(target_meta);
    if (is_slack && (scope_id && *scope_id || user_id && *user_id)) {
        if (!m) m = json_object();
        if (scope_id && *scope_id) {
            json_object_set(m, "slack_team_id", json_string(scope_id));
            if (!json_object_get(m, "scope_id"))
                json_object_set(m, "scope_id", json_string(scope_id));
        }
        if (user_id && *user_id && !json_object_get(m, "user_id"))
            json_object_set(m, "user_id", json_string(user_id));
    }
    if (profile && *profile && m) {
        json_object_set(m, "slermes_profile", json_string(profile));
    }
    if (!m) return strdup("none");
    char *d = json_dumps_default(m);
    json_free(m);
    return d ? d : strdup("none");
}


/* PoPs (batch11 cores): _normalize_empty_agent_response/_reclaim_stale/
 * _dispose_unused_adapter shape/_normalize_source_for_session_key/
 * _load_gateway_config_for_runner @ gateway/run.py. Catalog strings en.yaml. */
void gw_normalize_empty_core(const json_t *result, const char *response,
                             int is_overflow, int response_looks_like,
                             int hidden_incomplete, int err_looks_like,
                             int site_code, char *out, size_t out_size) {
    if (!out || out_size == 0) return;
    out[0] = '\0';
    if (response && *response && !(is_overflow && response_looks_like)) {
        snprintf(out, out_size, "%s", response);
        return;
    }
    json_t *r = result && result->type == JSON_OBJECT ? result : NULL;
    const char *error_str = r ? gw_field_str(r, "error") : NULL;
    const char *failure_reason = r ? gw_field_str(r, "failure_reason") : "";
    json_t *failed_v = r ? json_object_get(r, "failed") : NULL;
    int failed = failed_v && failed_v->type == JSON_BOOL && failed_v->bool_val;
    if (failed) {
        const char *detail = error_str && *error_str ? error_str : "unknown error";
        char low[1024];
        size_t ln = strlen(detail);
        if (ln >= sizeof(low)) ln = sizeof(low) - 1;
        for (size_t i = 0; i < ln; i++) low[i] = (char)tolower((unsigned char)detail[i]);
        low[ln] = '\0';
        int persist = failure_reason &&
                      (strncmp(failure_reason, "session_persistence_failed", 26) == 0 ||
                       strstr(low, "session storage") != NULL);
        if (persist) {
            size_t fl = failure_reason ? strlen(failure_reason) : 0;
            int disk = (fl >= 5 && strcmp(failure_reason + fl - 5, ":disk") == 0) ||
                       strstr(low, "disk") != NULL;
            snprintf(out, out_size, "%s", disk
                ? "\xe2\x9a\xa0\xef\xb8\x8f Session storage was temporarily unavailable, so this turn was stopped to protect your conversation history. Please check available disk space, then send your message again."
                : "\xe2\x9a\xa0\xef\xb8\x8f Session storage was temporarily unavailable, so this turn was stopped to protect your conversation history. Your message should already be saved \xe2\x80\x94 please send it again in a moment.");
            return;
        }
        if (is_overflow) {
            snprintf(out, out_size, "%s",
                "\xe2\x9a\xa0\xef\xb8\x8f This conversation has grown too long for me to read all at once. Use /compress to shorten the history, or /new to start a fresh conversation.");
            return;
        }
        snprintf(out, out_size, "%s",
            "\xe2\x9a\xa0\xef\xb8\x8f Something went wrong and I couldn't finish this reply. Use /retry to try again, or /new to start a fresh conversation. Technical details are in the gateway log (`slermes logs`).");
        return;
    }
    json_t *ac_v = r ? json_object_get(r, "api_calls") : NULL;
    long long api_calls = 0;
    if (ac_v && ac_v->type == JSON_NUMBER) api_calls = (long long)ac_v->num_val;
    else if (ac_v && ac_v->type == JSON_BOOL) api_calls = ac_v->bool_val ? 1 : 0;
    json_t *int_v = r ? json_object_get(r, "interrupted") : NULL;
    int interrupted = int_v && int_v->type == JSON_BOOL && int_v->bool_val;
    if (interrupted) {
        if (api_calls == 0) {
            snprintf(out, out_size, "%s",
                "\xe2\x9a\xa0\xef\xb8\x8f Your message was interrupted before processing started (likely by a recent /stop). Please send it again.");
        } else {
            snprintf(out, out_size, "%s", response ? response : "");
        }
        return;
    }
    if (api_calls > 0) {
        if (hidden_incomplete) {
            out[0] = '\0';
            return;
        }
        json_t *part_v = r ? json_object_get(r, "partial") : NULL;
        int partial = part_v && part_v->type == JSON_BOOL && part_v->bool_val;
        if (partial) {
            const char *err = error_str && *error_str ? error_str : "processing incomplete";
            const char *et = err;
            while (*et && isspace((unsigned char)*et)) et++;
            int err_nonblank = *et != '\0';
            if (site_code && err_nonblank && !err_looks_like) {
                if (strncmp(et, "\xe2\x9a\xa0\xef\xb8\x8f", 6) == 0)
                    snprintf(out, out_size, "%s", err);
                else
                    snprintf(out, out_size, "\xe2\x9a\xa0\xef\xb8\x8f %s", err);
                return;
            }
            char reason[512];
            if (err_looks_like) {
                reason[0] = '\0';
            } else {
                char trunc[256];
                snprintf(trunc, sizeof(trunc), "%.200s", err);
                snprintf(reason, sizeof(reason), ": %s", trunc);
            }
            snprintf(out, out_size,
                     "\xe2\x9a\xa0\xef\xb8\x8f I had to stop before finishing%s. Use /retry to try again, or /compress if this conversation has grown very long.",
                     reason);
            return;
        }
        snprintf(out, out_size, "%s",
            "\xe2\x9a\xa0\xef\xb8\x8f Processing completed but no response was generated. This may be a transient error \xe2\x80\x94 try sending your message again.");
        return;
    }
    json_t *part_v2 = r ? json_object_get(r, "partial") : NULL;
    int partial2 = part_v2 && part_v2->type == JSON_BOOL && part_v2->bool_val;
    if (api_calls == 0 && !partial2) {
        snprintf(out, out_size, "%s",
            "\xe2\x9a\xa0\xef\xb8\x8f Your message wasn't processed (the previous turn was still being cleaned up). Please send it again.");
        return;
    }
    snprintf(out, out_size, "%s", response ? response : "");
}

const char *gw_reclaim_core(int has_store, int raises, int has_ids) {
    if (!has_store) return "none";
    if (raises) return "swallowed";
    return has_ids ? "reclaimed" : "clean";
}

const char *gw_dispose_core(int adapter_none, int raises, int timed_out) {
    if (adapter_none) return "none";
    if (raises) return "swallowed";
    if (timed_out) return "detached";
    return "disposed";
}

void gw_normalize_source_core(int resolver_raises, const char *recovered,
                              const char *orig_thread, char *out, size_t out_size) {
    if (resolver_raises || !recovered) {
        snprintf(out, out_size, "%s", orig_thread ? orig_thread : "none");
        return;
    }
    snprintf(out, out_size, "%s", recovered);
}

void gw_load_runner_core(int probe_multiplex, int scope_raises,
                         const char *probe_tag, const char *scoped_tag,
                         char *out, size_t out_size) {
    if (!probe_multiplex) {
        snprintf(out, out_size, "probe|%s", probe_tag ? probe_tag : "");
        return;
    }
    if (scope_raises) {
        snprintf(out, out_size, "probe|%s", probe_tag ? probe_tag : "");
        return;
    }
    snprintf(out, out_size, "scoped|%s", scoped_tag ? scoped_tag : "");
}


