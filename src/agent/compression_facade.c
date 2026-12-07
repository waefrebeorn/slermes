/*
 * compression_facade.c — C home for upstream Hermes agent/compression_facade.py.
 *
 * PoP: w10_compression_e64919_timeout_fallback_prompt @ agent/compression_facade.py:_timeout_fallback_prompt
 * PoP: w10_compression_e64919_warn_commit_overrun @ agent/compression_facade.py:_warn_commit_overrun
 * PoP: w10_compression_e64919_compression_timeout_warning @ agent/compression_facade.py:_report_compression_timeout
 *
 * The host-side _compress_context wrapper is thread/fence/agent-MRO bound and
 * stays in Python. These exports cover its pure decision and warning-text core:
 * the lazy prompt fallback and the two user-visible timeout messages.
 */
#include "noc_w10_compression_e64919.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *xstrdup(const char *s) {
    if (!s) s = "";
    size_t n = strlen(s) + 1;
    char *p = (char *)malloc(n);
    if (p) memcpy(p, s, n);
    return p;
}

char *w10_compression_e64919_timeout_fallback_prompt(const char *cached, int build_ok,
                                                     const char *built, const char *system_message) {
    if (cached && cached[0]) return xstrdup(cached);
    if (build_ok) return xstrdup(built);
    return xstrdup(system_message);
}

char *w10_compression_e64919_warn_commit_overrun(double waited, double ceiling) {
    char buf[512];
    snprintf(buf, sizeof(buf),
             "⚠ Context compression commit is taking unusually long (%.0fs, ceiling %.0fs). "
             "Waiting for it to finish safely — if this persists, check SessionDB health (disk / lock contention).",
             waited, ceiling);
    return xstrdup(buf);
}

char *w10_compression_e64919_compression_timeout_warning(double idle, double waited,
                                                         double total_ceiling, double since_progress,
                                                         int total_exhausted, int progress_observed) {
    (void)total_ceiling;
    (void)since_progress;
    char buf[768];
    if (total_exhausted) {
        const char *progress = progress_observed ? " after summary output was observed" : "";
        snprintf(buf, sizeof(buf),
                 "⚠ Context compression reached its total ceiling after %.1fs%s. No messages were "
                 "dropped — continuing without compression. Run /compress to retry or /new for a clean session.",
                 waited, progress);
    } else {
        snprintf(buf, sizeof(buf),
                 "⚠ Context compression timed out after %.1fs with no output from the summary model. "
                 "No messages were dropped — continuing without compression. Run /compress to retry, /new "
                 "for a clean session, or check auxiliary.compression.",
                 idle);
    }
    return xstrdup(buf);
}

/* PoPs (batch1 cores): _coerce_max_tokens/_compute_threshold_tokens/
 * _effective_threshold_percent/_compute_summary_budget @ agent/context_compressor.py. */
long long gw_ctx_coerce_max_core(int kind, double num_val, const char *str_val) {
    long long v;
    if (kind == 0 || kind == 2) {
        v = (long long)num_val;
    } else if (kind == 1) {
        if (!str_val) return -1;
        const char *s = str_val;
        while (*s && isspace((unsigned char)*s)) s++;
        size_t len = strlen(s);
        while (len > 0 && isspace((unsigned char)s[len - 1])) len--;
        if (len == 0) return -1;
        size_t i = (s[0] == '+' || s[0] == '-') ? 1 : 0;
        if (i >= len) return -1;
        for (size_t j = i; j < len; j++) {
            unsigned char c = (unsigned char)s[j];
            if (!(isdigit(c) || c == '_')) return -1;
        }
        v = strtoll(s, NULL, 10);
    } else {
        return -1;
    }
    return v > 0 ? v : -1;
}

long long gw_ctx_threshold_core(long long context_length, double threshold_percent,
                                int has_max, long long max_tokens) {
    long long effective_window = context_length - (has_max ? max_tokens : 0);
    if (effective_window <= 0) effective_window = context_length;
    long long pct_value = (long long)(effective_window * threshold_percent);
    long long floored = pct_value > 64000 ? pct_value : 64000;
    long long trigger_cap = (long long)(effective_window * 0.85);
    if (effective_window > 0 && floored > pct_value && floored > trigger_cap) {
        floored = pct_value > trigger_cap ? pct_value : trigger_cap;
    }
    if (effective_window > 0 && floored >= effective_window) {
        long long cap2 = effective_window - 1;
        long long r = trigger_cap < cap2 ? trigger_cap : cap2;
        return r > 1 ? r : 1;
    }
    return floored;
}

double gw_ctx_effective_pct_core(long long context_length, double threshold_percent) {
    if (context_length && context_length < 512000) {
        return threshold_percent > 0.75 ? threshold_percent : 0.75;
    }
    return threshold_percent;
}

long long gw_ctx_summary_budget_core(long long content_tokens, long long max_summary_tokens) {
    long long budget = (long long)(content_tokens * 0.20);
    long long hi = budget < max_summary_tokens ? budget : max_summary_tokens;
    return hi > 2000 ? hi : 2000;
}
