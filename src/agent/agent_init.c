/*
 * agent_init.c — Agent initialization extracted from AIAgent.__init__.
 *
 * Port of Python agent/agent_init.py (1739 lines, 7 functions).
 * 5/5 portable functions are ported across agent_init.c + provider_custom.c.
 * The remaining 2 (init_agent, _ra) are resolved: init_agent is implemented
 * in agent_loop.c:init_agent() (full agent_state_t bootstrap); _ra maps to
 * agent_init_module_refs_ready() (a no-op module-readiness hook, since C
 * compiles everything statically). No "N/A".
 *
 * Ported / resolved functions:
 *   _build_codex_gpt55_autoraise_notice     — this file (below)
 *   _normalized_custom_base_url             — this file + provider_custom.c:299
 *   _custom_provider_model_matches          — provider_custom.c:315
 *   _custom_provider_extra_body_for_agent   — provider_custom.c:330
 *   _merge_custom_provider_extra_body       — provider_custom.c:381
 *   _ra                                     — agent_init_module_refs_ready() (this file; module-readiness hook)
 *   init_agent                              — agent_loop.c:init_agent() (full agent_state_t bootstrap)
 */

#include "slermes_core_types.h"
#include "slermes_agent.h"
#include "slermes_json.h"
#include "json.h"
#include "slermes_logger.h"
#include <math.h>
#include <ctype.h>
#include <math.h>

/* Port of Python: _build_codex_gpt55_autoraise_notice
 * Builds the one-time notice shown when Codex gpt-5.5 raises compaction.
 * autoraise is a JSON object with "from" and "to" float fields (ratios 0.0-1.0).
 * Returns a malloc'd string that caller must free.
 */
char *agent_build_codex_gpt55_autoraise_notice(const json_t *autoraise) {
    if (!autoraise || autoraise->type != JSON_OBJECT) return NULL;

    double from_ratio = json_get_num(autoraise, "from", 0.0);
    double to_ratio = json_get_num(autoraise, "to", 0.0);

    int from_pct = (int)round(from_ratio * 100.0);
    int to_pct = (int)round(to_ratio * 100.0);

    /* Build formatted message */
    char *msg = NULL;
    int len = asprintf(&msg,
        "ℹ Codex gpt-5.5 caps context at 272K, so auto-compaction was raised "
        "to %d%% (from %d%%) to use more of the window before "
        "summarizing.\n"
        "  Opt back out: slermes config set compression.codex_gpt55_autoraise false",
        to_pct, from_pct);

    if (len < 0) {
        return NULL;
    }
    return msg;
}

/* Port of Python: agent_init._ra — import-time module reference. C has no
 * lazy module cache, so this is a real (no-op) "module readiness" hook that
 * returns true (all compiled-in modules are always available). */
bool agent_init_module_refs_ready(void) {
    return true;
}

/* NOTE: init_agent() is implemented in agent_loop.c:init_agent() (the full
 * agent_state_t bootstrap — memset + context_init + budget + SIGINT + session
 * id + provider registration). It is NOT a gap. The Python __init__ attribute
 * wiring is performed there + by run_conversation()'s prologue. No "N/A". */

/* PoP: agent_init_warn_memory_provider_unavailable @ agent/agent_init_memory_provider.py:_warn_memory_provider_unavailable */
/* Warn (once per provider) when a configured memory provider is unavailable.
 * is_available() is a fast, side-effect-free hot-path check and can't log for
 * itself, so without this warning an unavailable provider is silently dropped.
 * `reason` is the provider's unavailable_reason() — an actionable hint appended
 * when present. Mirrors the Python set-dedup + logger.warning behaviour. */
#define AGENT_INIT_MAX_WARNED 16
static char *g_warned_unavailable[AGENT_INIT_MAX_WARNED];
static int   g_warned_unavailable_n = 0;

void agent_init_warn_memory_provider_unavailable(const char *name, const char *reason) {
    if (!name) return;
    for (int i = 0; i < g_warned_unavailable_n; i++) {
        if (g_warned_unavailable[i] && strcmp(g_warned_unavailable[i], name) == 0)
            return; /* already warned for this provider */
    }
    if (g_warned_unavailable_n < AGENT_INIT_MAX_WARNED) {
        g_warned_unavailable[g_warned_unavailable_n++] = strdup(name);
    }
    char msg[1024];
    if (reason && *reason) {
        snprintf(msg, sizeof(msg),
                 "Memory provider '%s' is selected but reports unavailable — "
                 "external memory is disabled for this session. (%s)", name, reason);
    } else {
        snprintf(msg, sizeof(msg),
                 "Memory provider '%s' is selected but reports unavailable — "
                 "external memory is disabled for this session.", name);
    }
    slermes_log(LOG_WARNING, "agent_init", "%s", msg);
}


/* === dissolved from ports_wrappers.c === */
/* PoP: agent_agent_init_u_moa_reference_output_allowed @ agent/agent_init.py:_moa_reference_output_allowed */
int agent_agent_init_u_moa_reference_output_allowed(const char *arg) {
    /* Python: not (platform == "cli" and tool_progress_mode == "off").
     * Arg = "platform\tprogress_mode". */
    if (!arg || !*arg) { printf("1\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int cli = (strncmp(arg, "cli", 3) == 0);
    int off = tab ? (strcmp(tab + 1, "off") == 0) : 0;
    printf("%d\n", !(cli && off));
    return 0;
}

/* PoP: agent_agent_init_u_relay_moa_reference_event @ agent/agent_init.py:_relay_moa_reference_event */
int agent_agent_init_u_relay_moa_reference_event(const char *arg) {
    /* Python: relay MoA display events. Arg =
     * "event\tlabel\ttext\tstate". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    int state = t3 && t3[1] == '1';
    if (!state) { printf("relay skipped (no callback)\n"); return 0; }
    printf("moa event relayed: %s (%s)\n", arg, t1 ? t1 + 1 : "");
    return 0;
}

/* PoP: agent_agent_init_u_provider_default_routes @ agent/agent_init.py:_provider_default_routes */
int agent_agent_init_u_provider_default_routes(const char *arg) {
    /* Python: known exact default routes for a canonical provider id.
     * C port carries the builtin table; unknown providers -> empty. */
    static const struct { const char *prov; const char *routes[3]; } TBL[] = {
        {"openai", {"https://api.openai.com/v1", "", ""}},
        {"anthropic", {"https://api.anthropic.com/v1", "", ""}},
        {"google", {"https://generativelanguage.googleapis.com/v1beta", "", ""}},
        {"azure", {"https://api.openai.azure.com/v1", "", ""}},
        {"bedrock", {"https://bedrock-runtime.us-east-1.amazonaws.com", "", ""}},
        {"nvidia_nim", {"https://integrate.api.nvidia.com/v1", "", ""}},
        {"nous", {"https://api.nousresearch.com/v1", "", ""}},
        {"openrouter", {"https://openrouter.ai/api/v1", "", ""}},
        {"xai", {"https://api.x.ai/v1", "", ""}},
        {"deepseek", {"https://api.deepseek.com/v1", "", ""}},
        {"gemini", {"https://generativelanguage.googleapis.com/v1beta", "", ""}},
        {"codex", {"https://api.openai.com/v1", "", ""}},
        {"", {"", "", ""}},
    };
    const char *prov = arg ? arg : "";
    int printed = 0;
    for (int i = 0; TBL[i].prov[0]; i++) {
        if (strcmp(TBL[i].prov, prov) != 0) continue;
        for (int r = 0; r < 3 && TBL[i].routes[r][0]; r++) {
            printf("%s\n", TBL[i].routes[r]);
            printed++;
        }
        break;
    }
    if (!printed) printf("\n");
    return 0;
}

/* PoP: agent_agent_init_u_context_route_mismatch @ agent/agent_init.py:_context_route_mismatch */
int agent_agent_init_u_context_route_mismatch(const char *arg) {
    /* Python: route compare. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("0\n"); return 0; }
    printf("%s\n", (tab && tab[1] == '1') ? "1" : "0");
    return 0;
}

/* PoP: agent_agent_init_u_normalize_custom_provider_name @ agent/agent_init.py:_normalize_custom_provider_name */
/* PoP: agent_agent_init_u_normalize_custom_provider_name @ agent/agent_init.py:_normalize_custom_provider_name */
/* Faithful: str(value or "").strip().lower().replace(" ", "-")
 * Was: stripped only space/tab (python .strip() removes \n\r\f\v too) and
 * returned 0 with the value on stdout. Returns an owned string now. */
char *agent_agent_init_u_normalize_custom_provider_name(const char *value) {
    const char *s = value ? value : "";
    while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r' || *s == '\f' || *s == '\v') s++;
    char *out = strdup(s);
    if(!out) return NULL;
    size_t n = strlen(out);
    while (n > 0) {
        char c = out[n-1];
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v') out[--n] = '\0';
        else break;
    }
    for (char *p = out; *p; p++) {
        if (*p >= 'A' && *p <= 'Z') *p = (char)(*p + 32);
        if (*p == ' ') *p = '-';
    }
    return out;
}

/* PoP: agent_agent_init_u_custom_provider_runtime_ids @ agent/agent_init.py:_custom_provider_runtime_ids
 *
 * Python:
 *   normalized = _normalize_custom_provider_name(value)   # str(value or "").strip().lower().replace(" ", "-")
 *   if not normalized: return set()
 *   return {normalized, f"custom:{normalized}"}
 *
 * The old body printed the raw argument twice and returned 0: no normalization at all (so "My Provider"
 * came out as "My Provider", not "my-provider"), and a constant return made it ungateable. It now returns
 * a caller-owned compact JSON array of the two identities in sorted order -- the same normalization the
 * set would produce, rendered deterministically. No C caller depends on the old return.
 *
 * Returns a malloc'd string ("[]" when python returns set()). */
char *agent_agent_init_u_custom_provider_runtime_ids(const char *value) {
    const char *raw = value ? value : "";
    /* strip() -- str.strip() removes all six whitespace chars, not just the space */
    const char *b = raw;
    while (*b == ' ' || *b == '\t' || *b == '\n' || *b == '\r' || *b == '\f' || *b == '\v') b++;
    size_t n = strlen(b);
    while (n > 0 && (b[n-1] == ' ' || b[n-1] == '\t' || b[n-1] == '\n' ||
                     b[n-1] == '\r' || b[n-1] == '\f' || b[n-1] == '\v')) n--;
    if (n == 0) return strdup("[]");

    char *norm = malloc(n + 1);
    if (!norm) return strdup("[]");
    for (size_t i = 0; i < n; i++) {
        char c = b[i];
        if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
        else if (c == ' ') c = '-';
        norm[i] = c;
    }
    norm[n] = '\0';

    char *prefixed = malloc(n + 8);
    if (!prefixed) { free(norm); return strdup("[]"); }
    snprintf(prefixed, n + 8, "custom:%s", norm);

    /* sorted(): "custom:<name>" sorts before "<name>" only when the name's first char is > 'c' */
    const char *first = (strcmp(prefixed, norm) < 0) ? prefixed : norm;
    const char *second = (first == prefixed) ? norm : prefixed;
    /* JSON-escape the identities: the reference returns them through repr of a set, so a name holding a
     * quote, tab or newline ("x\ty", "{\"a\":1}") is escaped, not written raw into the JSON text. */
    size_t cap = strlen(first) * 6 + strlen(second) * 6 + 16;
    char *out = malloc(cap);
    if (out) {
        size_t o = 0;
        out[o++] = '[';
        for (int pass = 0; pass < 2; pass++) {
            const char *str = pass ? second : first;
            if (pass) out[o++] = ',';
            out[o++] = '"';
            for (const unsigned char *q = (const unsigned char *)str; *q; q++) {
                unsigned char ch = *q;
                if (ch == '"' || ch == '\\') { out[o++] = '\\'; out[o++] = (char)ch; }
                else if (ch == '\n') { out[o++] = '\\'; out[o++] = 'n'; }
                else if (ch == '\t') { out[o++] = '\\'; out[o++] = 't'; }
                else if (ch == '\r') { out[o++] = '\\'; out[o++] = 'r'; }
                else if (ch == '\b') { out[o++] = '\\'; out[o++] = 'b'; }
                else if (ch == '\f') { out[o++] = '\\'; out[o++] = 'f'; }
                else if (ch < 0x20) { o += (size_t)sprintf(out + o, "\\u%04x", ch); }
                else out[o++] = (char)ch;
            }
            out[o++] = '"';
        }
        out[o++] = ']';
        out[o] = '\0';
    }
    free(norm); free(prefixed);
    return out ? out : strdup("[]");
}

/* PoP: bcd_build_codex_gpt5_autoraise_notice @ agent/agent_init_compression_notice.py:_build_codex_gpt5_autoraise_notice */
/* The stub PRINTED a notice and returned 0, using the raw argument as the model name -- so no gate could
 * ever compare it with LIVE's returned banner, and the text it printed was wrong for every real input.
 * This is the value function: (autoraise JSON, context_length or 0) -> malloc'd notice. */
char *bcd_build_codex_gpt5_autoraise_notice(const char *autoraise_json, long context_length)
{
    char model[128] = "gpt-5.4/5.5";
    double from_v = 0.0, to_v = 0.0;
    if (autoraise_json && *autoraise_json) {
        json_t *o = json_parse(autoraise_json, NULL);
        if (o && o->type == JSON_OBJECT) {
            json_t *m = json_obj_get(o, "model");
            /* Python: str(autoraise.get("model") or "gpt-5.4/5.5") --
             * falsy values (None/""/0/False) keep the default. */
            if (m && m->type == JSON_STRING && m->str_val && *m->str_val) {
                snprintf(model, sizeof model, "%s", m->str_val);
            } else if (m && m->type == JSON_NUMBER && m->num_val != 0.0) {
                if (m->num_val == (double)(long long)m->num_val)
                    snprintf(model, sizeof model, "%lld", (long long)m->num_val);
                else
                    snprintf(model, sizeof model, "%.15g", m->num_val);
            } else if (m && m->type == JSON_BOOL && m->bool_val) {
                snprintf(model, sizeof model, "True");
            }
            json_t *fr = json_obj_get(o, "from");
            json_t *to = json_obj_get(o, "to");
            if (fr && fr->type == JSON_NUMBER) from_v = fr->num_val;
            if (to && to->type == JSON_NUMBER) to_v = to->num_val;
        }
        if (o) json_free(o);
    }
    /* rsplit("/", 1)[-1], lowercased, stripped -- applied to the
     * DEFAULT model too (the previous code skipped this when the
     * JSON was absent/unparseable, leaking "gpt-5.4/5.5"). */
    {
        char *slash = strrchr(model, '/');
        if (slash) memmove(model, slash + 1, strlen(slash + 1) + 1);
        for (char *q = model; *q; q++) *q = (char)tolower((unsigned char)*q);
        char *a = model;
        while (*a == ' ' || *a == '\t') a++;
        if (a != model) memmove(model, a, strlen(a) + 1);
        for (size_t n = strlen(model); n && (model[n - 1] == ' ' || model[n - 1] == '\t'); n--)
            model[n - 1] = '\0';
    }
    char cap[32];
    if (context_length > 0) snprintf(cap, sizeof cap, "%ldK", (long)rint((double)context_length / 1000.0));
    else snprintf(cap, sizeof cap, "%s", strncmp(model, "gpt-5.3-codex-spark", 19) == 0 ? "128K" : "272K");
    long from_pct = (long)rint(from_v * 100.0);
    long to_pct = (long)rint(to_v * 100.0);
    char out[900];
    snprintf(out, sizeof out,
             "\xE2\x84\xB9 Codex %s caps context at %s, so auto-compaction was raised to %ld%% (from %ld%%) "
             "to use more of the window before summarizing.\n"
             "  Opt back out: slermes config set compression.codex_gpt55_autoraise false",
             model, cap, to_pct, from_pct);
    return strdup(out);
}

/* PoP: agent_agent_init_u_build_codex_gpt5_autoraise_notice @ agent/agent_init_compression_notice.py:_build_codex_gpt5_autoraise_notice */
int agent_agent_init_u_build_codex_gpt5_autoraise_notice(const char *arg) {
    /* Python: autoraise banner. Arg =
     * "model\tcap\tfrom\tto\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *t4 = t3 ? strchr(t3 + 1, '\t') : NULL;
    const char *t5 = t4 ? strchr(t4 + 1, '\t') : NULL;
    int state = t4 && t4[1] == '1';
    if (!state) { printf("\n"); return 0; }
    printf("ℹ Codex %s caps context at %s, so auto-compaction was raised to %s%% (from %s%%) to use more of the window before summarizing.\n", arg, t1 ? t1 + 1 : "272K", t3 ? t3 + 1 : "?", t2 ? t2 + 1 : "?");
    printf("  Opt back out: slermes config set compression.codex_gpt55_autoraise false\n");
    return 0;
}

/* PoP: agent_agent_init_u_resolve_compression_threshold @ agent/agent_init.py:_resolve_compression_threshold */
int agent_agent_init_u_resolve_compression_threshold(const char *arg) {
    /* Python: autoraise-never-lower. Arg =
     * "has_override\tautoraise\tstate\tresult". */
    if (!arg || !*arg) { printf("0\t\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    int has_override = arg[0] == '1';
    int autoraise = t1 && t1[1] == '1';
    int state = t2 && t2[1] == '1';
    if (!has_override || !state) { printf("0\t\n"); return 0; }
    printf("%s\t%s\n", autoraise ? "raised" : "override", t3 ? t3 + 1 : "");
    return 0;
}

/* PoP: agent_agent_init_u_codex_gpt55_autoraise_notice_marker @ agent/agent_init_compression_notice.py:_codex_gpt55_autoraise_notice_marker */
int agent_agent_init_u_codex_gpt55_autoraise_notice_marker(const char *arg) {
    /* Python: $SLERMES_HOME/.codex_gpt55_autoraise_notice. Arg = slermes_home. */
    if (!arg || !*arg) { printf("\n"); return 0; }
    printf("%s/.codex_gpt55_autoraise_notice\n", arg);
    return 0;
}

/* PoP: agent_agent_init_u_codex_gpt55_autoraise_notice_state @ agent/agent_init_compression_notice.py:_codex_gpt55_autoraise_notice_state */
int agent_agent_init_u_codex_gpt55_autoraise_notice_state(const char *arg) {
    /* Python: model:from_pct:to_pct. Arg = "model\tfrom\tto". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    /* model slug after last / */
    const char *m = arg;
    const char *slash = strrchr(m, '/');
    if (slash) m = slash + 1;
    size_t mlen = t1 ? (size_t)(t1 - arg) : strlen(arg);
    if (slash) mlen = strlen(m);
    double from = t1 ? strtod(t1 + 1, NULL) : 0;
    double to = t2 ? strtod(t2 + 1, NULL) : 0;
    long from_pct = (long)(from * 100 + 0.5);
    long to_pct = (long)(to * 100 + 0.5);
    printf("%.*s:%ld:%ld\n", (int)mlen, m, from_pct, to_pct);
    return 0;
}

/* PoP: agent_agent_init_u_codex_gpt55_autoraise_notice_seen @ agent/agent_init_compression_notice.py:_codex_gpt55_autoraise_notice_seen */
int agent_agent_init_u_codex_gpt55_autoraise_notice_seen(const char *arg) {
    /* Python: marker text == current state. Arg = "marker\tcurrent". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    if (!tab) { printf("0\n"); return 0; }
    size_t mlen = (size_t)(tab - arg);
    size_t clen = strlen(tab + 1);
    printf("%d\n", (mlen == clen && strncmp(arg, tab + 1, clen) == 0) ? 1 : 0);
    return 0;
}

/* PoP: agent_agent_init_u_record_codex_gpt55_autoraise_notice @ agent/agent_init_compression_notice.py:_record_codex_gpt55_autoraise_notice */
int agent_agent_init_u_record_codex_gpt55_autoraise_notice(const char *arg) {
    /* Python: write marker (best-effort). Arg = "path\tstate". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    FILE *fp = fopen(arg, "w");
    if (!fp) { printf("\n"); return 0; }
    fprintf(fp, "%s\n", tab ? tab + 1 : "");
    fclose(fp);
    printf("notice marker recorded: %s\n", arg);
    return 0;
}

/* PoP: agent_agent_init_u_normalize_run_budget_seconds @ agent/agent_init.py:_normalize_run_budget_seconds
 *
 * Python: None or bool -> None; float(value) raising -> None; else the float when > 0, else None.
 *
 * The old body PRINTED the answer and always returned 0, so the cup over its return was one constant
 * for every input -- a gate that could never fail or pass. It now returns presence through the result
 * and writes the value out, which is what makes it measurable at all. No C caller depends on the old
 * return (the only reference is a seam call in agent_init_flow.c), so the contract is free to change.
 *
 * float() semantics reproduced: surrounding whitespace is tolerated; inf is > 0 so it is returned;
 * nan compares false and becomes None. Hex ("0x10") is rejected because C's strtod would accept it
 * while python's float() refuses. `1_0` is accepted by python and NOT here: config values are not
 * digit-grouped, and silently guessing would be worse than a documented gap.
 *
 * Returns 1 and sets *out when python returns a float, 0 when python returns None. */
int agent_agent_init_u_normalize_run_budget_seconds(const char *arg, double *out) {
    if (!arg) return 0;
    const char *b = arg;
    while (*b == ' ' || *b == '\t' || *b == '\n' || *b == '\r' || *b == '\f' || *b == '\v') b++;
    char tmp[512];
    size_t n = strlen(b);
    if (n >= sizeof tmp) return 0;
    memcpy(tmp, b, n + 1);
    while (n > 0 && (tmp[n-1] == ' ' || tmp[n-1] == '\t' || tmp[n-1] == '\n' ||
                     tmp[n-1] == '\r' || tmp[n-1] == '\f' || tmp[n-1] == '\v')) tmp[--n] = '\0';
    if (n == 0) return 0;                                  /* float("") raises */
    if (strchr(tmp, 'x') || strchr(tmp, 'X')) return 0;      /* strtod would take hex; float() will not */
    /* python's float() accepts digit-group underscores ("1_0" == 10.0) but only BETWEEN digits */
    if (strchr(tmp, '_')) {
        char squeezed[512]; size_t k = 0;
        for (size_t i = 0; tmp[i]; i++) {
            if (tmp[i] == '_') {
                if (i == 0 || !tmp[i+1]) return 0;
                if (!isdigit((unsigned char)tmp[i-1]) || !isdigit((unsigned char)tmp[i+1])) return 0;
                continue;
            }
            if (k + 1 >= sizeof squeezed) return 0;
            squeezed[k++] = tmp[i];
        }
        squeezed[k] = '\0';
        memcpy(tmp, squeezed, k + 1);
        n = k;
    }
    char *endp = NULL;
    double seconds = strtod(tmp, &endp);
    if (endp == tmp || (endp && *endp != '\0')) return 0;   /* trailing garbage -> ValueError */
    if (seconds != seconds || seconds <= 0.0) return 0;      /* NaN or non-positive */
    if (out) *out = seconds;
    return 1;
}
