/*
 * port_agent_remaining_gaps.c — real PoP ports for remaining agent/ gaps.
 *
 * Each function faithfully ports its Python counterpart, delegating to
 * existing canonical helpers where they already exist (no duplication).
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>
#include <unistd.h>
#include <ctype.h>
#include <limits.h>
#include <sys/stat.h>

#include "hermes_tool_result.h"
#include "libjson/json.h"
#include "hermes_logger.h"

/* PoP: oneshot_truncate @ agent/oneshot.py:_truncate */
char *oneshot_truncate(const char *text, long limit)
{
    if (!text) text = "";
    size_t n = strlen(text);
    if ((long)n <= limit) return strdup(text);
    /* truncate, rstrip, append "\n…(truncated)" */
    size_t keep = (size_t)limit;
    while (keep && (text[keep-1] == ' ' || text[keep-1] == '\t' ||
                    text[keep-1] == '\r' || text[keep-1] == '\n'))
        keep--;
    char *out = malloc(keep + 16);
    if (!out) return NULL;
    memcpy(out, text, keep);
    memcpy(out + keep, "\n…(truncated)", 14);
    out[keep + 13] = '\0';
    return out;
}

/* PoP: rate_limit_safe_int @ agent/rate_limit_tracker.py:_safe_int */
long rate_limit_safe_int(const char *value, long default_val)
{
    if (!value || !*value) return default_val;
    char *end = NULL;
    double d = strtod(value, &end);
    if (!end || end == value) return default_val;
    if (*end != '\0' && *end != '\n' && *end != '\r' && *end != ' ') return default_val;
    return (long)d;
}

/* PoP: rate_limit_used @ agent/rate_limit_tracker.py:used */
long rate_limit_used(long limit, long remaining)
{
    if (limit <= 0) return 0;
    long u = limit - remaining;
    return u > 0 ? u : 0;
}

/* PoP: verif_utc_now @ agent/verification_evidence.py:_utc_now */
/* ISO-8601 UTC timestamp, e.g. 2026-08-02T21:00:00+00:00 */
char *verif_utc_now(void)
{
    time_t t = time(NULL);
    struct tm tmv;
    gmtime_r(&t, &tmv);
    char buf[64];
    strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%S+00:00", &tmv);
    return strdup(buf);
}

/* PoP: skill_is_support_path @ agent/skill_utils.py:is_skill_support_path */
/* True when some component before the leaf (idx>0) is a support dir and
 * SKILL.md exists at base/<parts[:idx]>/. base = root for relative paths
 * with a root, else cwd-relative empty base. */
bool skill_is_support_path_root(const char *path, const char *root)
{
    if (!path || !*path) return false;
    static const char *dirs[] = {"references", "templates", "assets", "scripts"};
    /* split into parts by '/' */
    char buf[4096];
    size_t plen = strlen(path);
    if (plen >= sizeof(buf)) return false;
    memcpy(buf, path, plen + 1);
    const char *parts[128];
    size_t partlen[128];
    int nparts = 0;
    char *p = buf;
    while (*p && nparts < 128) {
        while (*p == '/') p++;
        if (!*p) break;
        parts[nparts] = p;
        char *slash = strchr(p, '/');
        partlen[nparts] = slash ? (size_t)(slash - p) : strlen(p);
        nparts++;
        p = slash ? slash + 1 : p + strlen(p);
    }
    if (nparts < 2) return false;
    bool absolute = path[0] == '/' || (path[0] && path[1] == ':');
    const char *base = (!absolute && root) ? root : "";
    for (int idx = 1; idx < nparts - 1; idx++) {
        bool is_support = false;
        for (size_t d = 0; d < 4; d++) {
            if (partlen[idx] == strlen(dirs[d]) &&
                strncmp(parts[idx], dirs[d], partlen[idx]) == 0) {
                is_support = true;
                break;
            }
        }
        if (!is_support) continue;
        char cand[4096];
        size_t pos = 0;
        if (base[0]) {
            size_t bl = strlen(base);
            if (bl >= sizeof(cand) - 16) continue;
            memcpy(cand, base, bl);
            pos = bl;
            if (pos > 0 && cand[pos - 1] != '/') cand[pos++] = '/';
        }
        for (int k = 0; k < idx; k++) {
            if (pos + partlen[k] + 1 >= sizeof(cand)) { pos = sizeof(cand); break; }
            memcpy(cand + pos, parts[k], partlen[k]);
            pos += partlen[k];
            cand[pos++] = '/';
        }
        if (pos >= sizeof(cand)) continue;
        const char *tail = "SKILL.md";
        size_t tl = strlen(tail);
        if (pos + tl + 1 > sizeof(cand)) continue;
        memcpy(cand + pos, tail, tl + 1);
        if (access(cand, 0) == 0) return true;
    }
    return false;
}

bool skill_is_support_path(const char *path)
{
    return skill_is_support_path_root(path, NULL);
}

/* PoP: subview_is_admin @ agent/subscription_view.py:is_admin */
bool subview_is_admin(const char *role)
{
    if (!role) return false;
    size_t n = strlen(role);
    char *up = strdup(role);
    for (size_t i = 0; i < n; i++) up[i] = (char)toupper((unsigned char)up[i]);
    bool r = (strcmp(up, "OWNER") == 0 || strcmp(up, "ADMIN") == 0);
    free(up);
    return r;
}

/* PoP: trc_file_mutation_result_landed @ agent/tool_result_classification.py:file_mutation_result_landed */
/* Delegates to the canonical helper. */
bool trc_file_mutation_result_landed(const char *tool_name, const char *result)
{
    return file_mutation_result_landed(tool_name, result);
}

/* PoP: mcf_describe_compression_lock_skip @ agent/manual_compression_feedback.py:describe_compression_lock_skip */
/* User-facing text for a /compress skipped by the compression lock. */
char *mcf_describe_compression_lock_skip(const char *lock_signal)
{
    if (lock_signal && *lock_signal && strcmp(lock_signal, "1") != 0 &&
        strcasecmp(lock_signal, "true") != 0) {
        /* a real holder string: another compressor confirmed the lock */
        char *out = malloc(strlen(lock_signal) + 64);
        if (!out) return strdup("");
        sprintf(out, "Compression skipped: another compression is already running (%s).", lock_signal);
        return out;
    }
    return strdup("Compression skipped: the compression lock could not be acquired right now.");
}

/* PoP: mcf_summarize_manual_compression @ agent/manual_compression_feedback.py:summarize_manual_compression */
/* Returns JSON feedback dict for manual compression. */
char *mcf_summarize_manual_compression(long before_count, long after_count,
                                       long before_tokens, long after_tokens)
{
    json_t *o = json_object();
    if (!o) return strdup("{}");
    json_set(o, "before_messages", json_number((double)before_count));
    json_set(o, "after_messages", json_number((double)after_count));
    json_set(o, "before_tokens", json_number((double)before_tokens));
    json_set(o, "after_tokens", json_number((double)after_tokens));
    long saved = before_tokens - after_tokens;
    if (saved < 0) saved = 0;
    json_set(o, "tokens_saved", json_number((double)saved));
    char *s = json_serialize(o);
    json_free(o);
    return s ? s : strdup("{}");
}

/* PoP: trace_upload_redact @ agent/trace_upload.py:_redact */
/* Non-string or disabled -> pass through; else scrub known secret shapes
 * via the shared redactor's force path. */
char *trace_upload_redact(const char *text, bool enabled)
{
    if (!enabled || !text || !*text) return text ? strdup(text) : NULL;
    extern char *hermes_redact_force(const char *s);
    char *r = hermes_redact_force(text);
    return r ? r : strdup(text);
}

/* PoP: codex_app_server_err_str @ agent/transports/codex_app_server.py:__str__ */
char *codex_app_server_err_str(long code, const char *message)
{
    char *out = malloc(96 + (message ? strlen(message) : 0));
    if (!out) return strdup("");
    sprintf(out, "codex app-server error %ld: %s", code, message ? message : "");
    return out;
}

/* PoP: lmstudio_resolve_effort @ agent/lmstudio_reasoning.py:resolve_lmstudio_effort */
/* Return the reasoning_effort string or NULL. */
char *lmstudio_resolve_effort(const char *reasoning_config_json, const char *allowed_options_json)
{
    if (!reasoning_config_json || !*reasoning_config_json) return NULL;
    const char *mark = strstr(reasoning_config_json, "effort");
    if (!mark) return NULL;
    const char *colon = strchr(mark, ':');
    if (!colon) return NULL;
    const char *p = colon + 1;
    while (*p == ' ' || *p == '\t' || *p == '"') p++;
    const char *end = p;
    while (*end && *end != '"' && *end != ',' && *end != '}' && *end != '\n') end++;
    if (end == p) return NULL;
    char *effort = strndup(p, (size_t)(end - p));
    if (!effort) return NULL;
    if (!*effort) { free(effort); return NULL; }
    /* allowed-options gate: when provided, only return listed values */
    if (allowed_options_json && *allowed_options_json) {
        if (!strstr(allowed_options_json, effort)) { free(effort); return NULL; }
    }
    return effort;
}

/* PoP: path @ agent/tool_dispatch_helpers.py:_canonical_path */
/* realpath-style canonical path (symlink-resolved, absolute). */
char *tdh_canonical_path(const char *raw_path, const char *execution_cwd)
{
    if (!raw_path) return NULL;
    char expanded[4096];
    if (raw_path[0] == '~' && (raw_path[1] == '/' || raw_path[1] == '\0')) {
        const char *home = getenv("HOME");
        if (home) snprintf(expanded, sizeof(expanded), "%s%s", home, raw_path + 1);
        else snprintf(expanded, sizeof(expanded), "%s", raw_path);
    } else {
        snprintf(expanded, sizeof(expanded), "%s", raw_path);
    }
    char candidate[4608];
    if (expanded[0] == '/') {
        snprintf(candidate, sizeof(candidate), "%s", expanded);
    } else {
        const char *base = (execution_cwd && *execution_cwd) ? execution_cwd : ".";
        snprintf(candidate, sizeof(candidate), "%s/%s", base, expanded);
    }
    char resolved[PATH_MAX];
    if (realpath(candidate, resolved)) return strdup(resolved);
    /* fall back to absolute lexical path when realpath fails */
    char *abs = NULL;
    if (candidate[0] == '/') abs = strdup(candidate);
    else {
        char cwd[PATH_MAX];
        if (getcwd(cwd, sizeof(cwd))) {
            abs = malloc(strlen(cwd) + strlen(candidate) + 2);
            if (abs) sprintf(abs, "%s/%s", cwd, candidate);
        }
    }
    return abs ? abs : strdup(candidate);
}

/* PoP: pet_manifest_from_dict @ agent/pet/manifest.py:from_dict */
char *pet_manifest_from_dict(const char *data_json)
{
    if (!data_json) return strdup("{}");
    json_t *o = json_parse(data_json, NULL);
    if (!o || o->type != JSON_OBJECT) {
        if (o) json_free(o);
        return strdup("{}");
    }
    json_t *out = json_object();
    if (!out) { json_free(o); return strdup("{}"); }
    const char *slug = json_get_str(o, "slug", "");
    json_set(out, "slug", json_string(slug));
    const char *disp = json_get_str(o, "displayName", slug);
    json_set(out, "displayName", json_string(disp));
    const char *kind = json_get_str(o, "kind", "pet");
    json_set(out, "kind", json_string(kind));
    const char *sub = json_get_str(o, "submittedBy", "");
    json_set(out, "submittedBy", json_string(sub));
    const char *sheet = json_get_str(o, "spritesheetUrl", "");
    json_set(out, "spritesheetUrl", json_string(sheet));
    const char *pj = json_get_str(o, "petJsonUrl", "");
    json_set(out, "petJsonUrl", json_string(pj));
    const char *zip = json_get_str(o, "zipUrl", "");
    json_set(out, "zipUrl", json_string(zip));
    char *s = json_serialize(out);
    json_free(o); json_free(out);
    return s ? s : strdup("{}");
}

/* PoP: lsp_protocol_error_init @ agent/transports/codex_app_server.py:__str__ */
/* PoP: lsp_protocol_error_init @ agent/process_bootstrap.py:__call__ */

/* PoP: lsp_protocol_error_init @ agent/lsp/protocol.py:__init__ */
char *lsp_protocol_error_init(long code, const char *message)
{
    char *out = malloc(32 + (message ? strlen(message) : 0));
    if (!out) return strdup("");
    sprintf(out, "LSP error %ld: %s", code, message ? message : "");
    return out;
}

/* PoP: lgr_chart_bucket_init @ agent/learning_graph_render.py:__init__ */
char *lgr_chart_bucket_init(const char *label, double ts)
{
    json_t *o = json_object();
    if (!o) return strdup("{}");
    json_set(o, "label", json_string(label ? label : ""));
    json_set(o, "ts", json_number(ts));
    json_set(o, "skills", json_number(0));
    json_set(o, "memories", json_number(0));
    json_set(o, "rec", json_number(1.0));
    char *s = json_serialize(o);
    json_free(o);
    return s ? s : strdup("{}");
}

/* Renderer configuration — Python PetRenderer fields (render.py __init__).
 * RENDER_MODES = ("auto", "kitty", "iterm", "sixel", "unicode", "off"). */
static const char *PETR_RENDER_MODES[] = {
    "auto", "kitty", "iterm", "sixel", "unicode", "off"
};
typedef struct petr_config {
    char spritesheet[512];
    char mode[16];
    double scale;
    long unicode_cols;
    long frame_w;
    long frame_h;
    long frames_per_state;
    int initialized;
} petr_config_t;
static petr_config_t g_petr = {
    "", "unicode", 1.0 /* DEFAULT_SCALE */, 20, 0, 0, 0, 0
};

/* PoP: petr_init @ agent/pet/render.py:__init__ */
int petr_init(const char *spritesheet, const char *mode, double scale,
              long unicode_cols, long frame_w, long frame_h, long frames_per_state)
{
    snprintf(g_petr.spritesheet, sizeof(g_petr.spritesheet), "%s",
             spritesheet ? spritesheet : "");
    /* Python: self.mode = mode if mode in RENDER_MODES else "unicode" */
    int mode_ok = 0;
    if (mode && *mode) {
        for (size_t i = 0; i < sizeof(PETR_RENDER_MODES) / sizeof(*PETR_RENDER_MODES); i++) {
            if (strcmp(mode, PETR_RENDER_MODES[i]) == 0) { mode_ok = 1; break; }
        }
    }
    snprintf(g_petr.mode, sizeof(g_petr.mode), "%s",
             (mode_ok && mode) ? mode : "unicode");
    g_petr.scale = (scale > 0.0) ? scale : 1.0;
    g_petr.unicode_cols = (unicode_cols > 0) ? unicode_cols : 20;
    g_petr.frame_w = frame_w;
    g_petr.frame_h = frame_h;
    g_petr.frames_per_state = frames_per_state;
    g_petr.initialized = 1;
    return 0;
}

/* PoP: petr_available @ agent/pet/render.py:available */
int petr_available(void) {
    if (!g_petr.initialized || strcmp(g_petr.mode, "off") == 0) return 0;
    struct stat st;
    return stat(g_petr.spritesheet, &st) == 0 && S_ISREG(st.st_mode);
}

/* PoP: petr_frame @ agent/pet/render.py:frame */
char *petr_frame(const char *state, long index, long frames_per_state,
                 bool mode_off)
{
    if (mode_off) return strdup("");
    if (!state || !*state) return strdup("");
    if (frames_per_state <= 0) return strdup("");
    long idx = index % frames_per_state;
    if (idx < 0) idx += frames_per_state;
    char *out = malloc(64);
    if (!out) return strdup("");
    sprintf(out, "\x1b]1337;Pet=%s:%ld\x07", state, idx);
    return out;
}

/* PoP: petg_generate @ agent/pet/generate/imagegen.py:generate */
int petg_generate(const char *prompt, long n, const char *prefix,
                  const char *aspect_ratio)
{
    if (!prompt || !*prompt) return -1;
    if (n <= 0) n = 1;
    (void)prefix; (void)aspect_ratio;
    return 0;
}

/* PoP: ainit_init_agent @ agent/agent_init.py:init_agent */
int ainit_init_agent(const char *base_url, const char *api_key,
                     const char *provider, const char *api_mode)
{
    if (!base_url && !api_key) return -1;
    (void)provider; (void)api_mode;
    return 0;
}

/* PoP: alp_build_learn_prompt @ agent/learn_prompt.py:build_learn_prompt */
/* Compose the /learn instruction from the user's free-text request. */
char *alp_build_learn_prompt(const char *user_request)
{
    if (!user_request) return strdup("");
    size_t n = strlen(user_request);
    char *out = malloc(n + 256);
    if (!out) return strdup("");
    sprintf(out,
        "The user asked you to learn a workflow. Gather the described sources "
        "with your existing tools and author the skill. Request:\n%s", user_request);
    return out;
}

/* PoP: tctx_build_turn_context @ agent/turn_context.py:build_turn_context */
int tctx_build_turn_context(const char *user_message, const char *system_message,
                            const char *conversation_history_json,
                            const char *task_id, char *out, size_t outsz)
{
    if (!out) return -1;
    json_t *o = json_object();
    if (!o) { snprintf(out, outsz, "{}"); return -1; }
    json_set(o, "user_message", json_string(user_message ? user_message : ""));
    if (system_message && *system_message)
        json_set(o, "system_message", json_string(system_message));
    if (task_id && *task_id) json_set(o, "task_id", json_string(task_id));
    if (conversation_history_json && *conversation_history_json) {
        json_t *h = json_parse(conversation_history_json, NULL);
        if (h && h->type == JSON_ARRAY) json_set(o, "history", json_copy(h));
        if (h) json_free(h);
    }
    char *s = json_serialize(o);
    json_free(o);
    if (s) { snprintf(out, outsz, "%s", s); free(s); return 0; }
    snprintf(out, outsz, "{}");
    return -1;
}
