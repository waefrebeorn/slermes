/*
 * context_compressor_pure.c — Faithful C11 port of the pure, self-contained
 * helper surface of agent/context_compressor.py.
 *
 * See include/context_compressor_pure.h for the full function list and the
 * Python provenance of each. No agent handle, no async/IO — just json_t
 * message-array + string transforms, plus the redaction and error-classifier
 * libraries already ported elsewhere in the tree.
 */

#include "context_compressor_pure.h"
#include "context_compressor_constants.h"
/* _SUMMARY_TOKENS_CEILING / _MIN_SUMMARY_TOKENS not yet exposed by the constants
 * header — mirror Python's literal values inline (see context_compressor.py). */
#define CC_MAX_SUMMARY_TOKENS_CEILING 10000L

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <time.h>

#include "slermes_redact.h"
#include "slermes_json.h"
#include "noc_w8_imagetoken_c457d3.h"
#include "libregex/slermes_regex.h"
#include "provider_metadata.h"  /* get_model_context_length() */

/* ── Shared constants (mirror the Python module-level literals) ─────────── */

static const char *SUMMARY_MISSING_CREDENTIAL_MARKERS[] = {
    "no api key was found",
    "no api key found",
    NULL,
};

static const char *SUMMARY_PERMANENT_QUOTA_MARKERS[] = {
    "insufficient_quota",
    "quota exceeded",
    "quota_exceeded",
    "out of funds",
    "out of credits",
    "out of credit",
    "out of extra usage",
    NULL,
};

#define CC_SKILL_PRUNE_RECENT_WINDOW 10
#define CC_SKILL_VIEW_PRUNE_MIN_CHARS 5000

/* ── _is_summary_access_or_quota_error ─────────────────────────────────── */

/* superseded by flow port (PoP credit moved there; wave13 DUP fix) */
bool cc_is_summary_access_or_quota_error(int status_code,
                                         const char *error_text,
                                         int classified_reason) {
    /* classified_reason mirrors liberrorclassifier failover_reason_t values. */
    if (classified_reason == 40 /* FAILOVER_RATE_LIMIT */)
        return false;
    if (classified_reason == 35 /* FAILOVER_AUTH */ ||
        classified_reason == 36 /* FAILOVER_AUTH_PERMANENT */)
        return true;

    const char *err = error_text ? error_text : "";
    size_t elen = strlen(err);
    char *low = malloc(elen + 1);
    if (!low) return false;
    for (size_t i = 0; i < elen; i++) low[i] = (char)tolower((unsigned char)err[i]);
    low[elen] = '\0';

    bool result = false;
    for (int i = 0; SUMMARY_MISSING_CREDENTIAL_MARKERS[i]; i++) {
        if (strstr(low, SUMMARY_MISSING_CREDENTIAL_MARKERS[i])) {
            result = true;
            goto done;
        }
    }

    if (status_code == 401 || status_code == 402 || status_code == 403) {
        result = true;
        goto done;
    }

    for (int i = 0; SUMMARY_PERMANENT_QUOTA_MARKERS[i]; i++) {
        if (strstr(low, SUMMARY_PERMANENT_QUOTA_MARKERS[i])) {
            result = true;
            goto done;
        }
    }

done:
    free(low);
    return result;
}

/* ── _skill_view_call_sites ───────────────────────────────────────────── */

/* PoP: cc_skill_view_call_sites @ agent/context_compressor.py:_skill_view_call_sites */
int cc_skill_view_call_sites(const json_t *messages,
                             cc_skill_view_site_t *sites, int limit) {
    if (!messages || !sites || limit <= 0) return 0;
    int count = 0;
    int n = (int)json_len(messages);
    for (int i = 0; i < n && count < limit; i++) {
        json_t *msg = json_get(messages, (size_t)i);
        if (!msg) continue;
        const char *role = json_get_str(msg, "role", "");
        if (strcmp(role, "assistant") != 0) continue;
        json_t *tool_calls = json_obj_get(msg, "tool_calls");
        if (!tool_calls) continue;
        int tn = (int)json_len(tool_calls);
        for (int j = 0; j < tn && count < limit; j++) {
            json_t *tc = json_get(tool_calls, (size_t)j);
            if (!tc) continue;
            json_t *fn = json_obj_get(tc, "function");
            if (!fn) continue;
            const char *name = json_get_str(fn, "name", "");
            const char *args_str = json_get_str(fn, "arguments", "");
            if (strcmp(name, "skill_view") != 0 || !args_str || !*args_str)
                continue;
            json_t *args = json_parse(args_str, NULL);
            if (!args) continue;
            const char *skill = json_get_str(args, "name", "");
            if (skill && *skill) {
                sites[count].index = i;
                sites[count].name = strdup(skill);
                count++;
            }
            json_free(args);
        }
    }
    return count;
}

/* ── _collect_ghosted_skill_names ─────────────────────────────────────── */

/* PoP: cc_collect_ghosted_skill_names @ agent/context_compressor.py:_collect_ghosted_skill_names */
int cc_collect_ghosted_skill_names(const json_t *turns,
                                    char **out_names, int limit) {
    if (!turns || !out_names || limit <= 0) return 0;

    int count = 0;

    /* call_id -> skill map */
    char *call_ids[256];
    char *call_skills[256];
    int nmap = 0;

    cc_skill_view_site_t sites[256];
    int nsites = cc_skill_view_call_sites(turns, sites,
                                          (int)(sizeof(sites) / sizeof(sites[0])));
    for (int i = 0; i < nsites && nmap < 256; i++) {
        json_t *msg = json_get(turns, (size_t)sites[i].index);
        if (!msg) continue;
        json_t *tool_calls = json_obj_get(msg, "tool_calls");
        if (!tool_calls) continue;
        int tn = (int)json_len(tool_calls);
        for (int j = 0; j < tn && nmap < 256; j++) {
            json_t *tc = json_get(tool_calls, (size_t)j);
            if (!tc) continue;
            json_t *fn = json_obj_get(tc, "function");
            if (!fn) continue;
            const char *name = json_get_str(fn, "name", "");
            if (strcmp(name, "skill_view") != 0) continue;
            const char *cid = json_get_str(tc, "id", "");
            if (!cid || !*cid) continue;
            call_ids[nmap] = strdup(cid);
            call_skills[nmap] = strdup(sites[i].name);
            nmap++;
        }
    }

    int nt = (int)json_len(turns);
    for (int i = 0; i < nt; i++) {
        json_t *msg = json_get(turns, (size_t)i);
        if (!msg) continue;
        json_t *content = json_obj_get(msg, "content");
        char *text = NULL;
        if (content && content->type == JSON_STRING) {
            text = strdup(json_get_str(content, "", ""));
        } else {
            text = context_compressor_content_text(content);
        }
        if (text) {
            char **pruned = malloc(sizeof(char *) * 64);
            int pcount = 0;
            context_compressor__extract_pruned_skill_names(text, pruned, &pcount, 64);
            for (int k = 0; k < pcount; k++) {
                bool dup = false;
                for (int o = 0; o < count; o++)
                    if (strcmp(out_names[o], pruned[k]) == 0) { dup = true; break; }
                if (!dup && count < limit) out_names[count++] = strdup(pruned[k]);
                free(pruned[k]);
            }
            free(pruned);
            free(text);
        }

        const char *role = json_get_str(msg, "role", "");
        if (strcmp(role, "tool") == 0) {
            json_t *c2 = json_obj_get(msg, "content");
            char *ttext = NULL;
            if (c2 && c2->type == JSON_STRING) ttext = strdup(json_get_str(c2, "", ""));
            else ttext = context_compressor_content_text(c2);
            if (ttext && (int)strlen(ttext) > CC_SKILL_VIEW_PRUNE_MIN_CHARS) {
                const char *tcid = json_get_str(msg, "tool_call_id", "");
                for (int m = 0; m < nmap; m++) {
                    if (strcmp(call_ids[m], tcid) == 0) {
                        bool dup = false;
                        for (int o = 0; o < count; o++)
                            if (strcmp(out_names[o], call_skills[m]) == 0) { dup = true; break; }
                        if (!dup && count < limit) out_names[count++] = strdup(call_skills[m]);
                        break;
                    }
                }
            }
            free(ttext);
        }
    }

    for (int i = 0; i < nmap; i++) { free(call_ids[i]); free(call_skills[i]); }
    for (int i = 0; i < nsites; i++) free(sites[i].name);
    return count;
}

/* ── _collect_protected_skill_names ───────────────────────────────────── */

/* PoP: cc_collect_protected_skill_names @ agent/context_compressor.py:_collect_protected_skill_names */
int cc_collect_protected_skill_names(const json_t *messages,
                                     int prune_boundary,
                                     char **out_names, int limit) {
    if (!messages || !out_names || limit <= 0) return 0;
    int total = (int)json_len(messages);
    if (total == 0) return 0;

    int recent_start = (total - CC_SKILL_PRUNE_RECENT_WINDOW > 0)
                           ? total - CC_SKILL_PRUNE_RECENT_WINDOW : 0;
    int tail_start = (prune_boundary > 0) ? prune_boundary : 0;

    char **tail_texts = malloc(sizeof(char *) * (total + 1));
    int ntail = 0;
    for (int i = tail_start; i < total; i++) {
        json_t *msg = json_get(messages, (size_t)i);
        if (!msg) continue;
        if (strcmp(json_get_str(msg, "role", ""), "user") != 0) continue;
        json_t *c = json_obj_get(msg, "content");
        char *t = NULL;
        if (c && c->type == JSON_STRING) t = strdup(json_get_str(c, "", ""));
        else t = context_compressor_content_text(c);
        if (t && *t) tail_texts[ntail++] = t;
    }

    int count = 0;
    cc_skill_view_site_t sites[256];
    int nsites = cc_skill_view_call_sites(messages, sites,
                                          (int)(sizeof(sites) / sizeof(sites[0])));
    for (int s = 0; s < nsites; s++) {
        int idx = sites[s].index;
        const char *skill = sites[s].name;
        if (!skill) continue;
        bool protect = false;
        if (idx >= recent_start) protect = true;
        if (idx >= tail_start) protect = true;
        if (!protect) {
            for (int t = 0; t < ntail; t++) {
                if (strstr(tail_texts[t], skill)) { protect = true; break; }
            }
        }
        if (protect) {
            char low[256];
            size_t sl = strlen(skill);
            if (sl >= sizeof(low)) sl = sizeof(low) - 1;
            for (size_t k = 0; k < sl; k++) low[k] = (char)tolower((unsigned char)skill[k]);
            low[sl] = '\0';
            bool dup = false;
            for (int o = 0; o < count; o++)
                if (strcmp(out_names[o], low) == 0) { dup = true; break; }
            if (!dup && count < limit) out_names[count++] = strdup(low);
        }
    }

    for (int i = 0; i < ntail; i++) free(tail_texts[i]);
    free(tail_texts);
    for (int i = 0; i < nsites; i++) free(sites[i].name);
    return count;
}

/* ── _redact_compaction_text ──────────────────────────────────────────── */

/* PoP: cc_redact_compaction_text @ agent/context_compressor.py:_redact_compaction_text */
char *cc_redact_compaction_text(const char *text) {
    /* Python force=True overrides security.redact_secrets=false — a summary is
     * a persistence boundary. The C redactor honors the config opt-out, so we
     * use the force variant which always redacts. */
    return slermes_redact_force(text ? text : "");
}

/* ── _serialized_length_for_budget ────────────────────────────────────── */

/* PoP: cc_serialized_length_for_budget @ agent/context_compressor.py:_serialized_length_for_budget */
int cc_serialized_length_for_budget(const json_t *value) {
    if (!value) return 0;
    if (value->type == JSON_STRING) {
        const char *s = json_get_str(value, "", "");
        return (int)strlen(s);
    }
    char *ser = json_serialize(value);
    if (!ser) return 0;
    int len = (int)strlen(ser);
    free(ser);
    return len;
}

/* ── _image_part_label ────────────────────────────────────────────────── */

/* PoP: cc_image_part_label @ agent/context_compressor.py:_image_part_label */
char *cc_image_part_label(const json_t *part) {
    if (!part) return strdup("[image]");
    const char *url = NULL;
    json_t *image_url = json_obj_get(part, "image_url");
    if (image_url && image_url->type == JSON_OBJECT)
        url = json_get_str(image_url, "url", "");
    else if (image_url && image_url->type == JSON_STRING)
        url = json_get_str(part, "image_url", "");
    else
        url = json_get_str(part, "url", "");
    if (url && (strncmp(url, "http://", 7) == 0 || strncmp(url, "https://", 8) == 0)) {
        size_t need = strlen(url) + 16;
        char *out = malloc(need);
        if (out) snprintf(out, need, "[image: %s]", url);
        return out;
    }
    return strdup("[image]");
}

/* ── _str_arg ─────────────────────────────────────────────────────────── */

/* PoP: cc_str_arg @ agent/context_compressor.py:_str_arg */
char *cc_str_arg(const json_t *args, const char *key, const char *def) {
    if (!args || !key) return def ? strdup(def) : strdup("");
    json_t *v = json_obj_get(args, key);
    if (!v) return def ? strdup(def) : strdup("");
    if (v->type == JSON_STRING) {
        return strdup(v->str_val ? v->str_val : "");
    }
    if (v->type == JSON_NULL) {
        return def ? strdup(def) : strdup("");
    }
    if (v->type == JSON_NUMBER) {
        char buf[64];
        double d = v->num_val;
        if (d == (double)(long long)d)
            snprintf(buf, sizeof(buf), "%lld", (long long)d);
        else
            snprintf(buf, sizeof(buf), "%.15g", d);
        return strdup(buf);
    }
    if (v->type == JSON_BOOL) {
        return strdup(v->bool_val ? "True" : "False");
    }
    /* Python str() for containers: repr-style with ", " separators */
    {
        extern char *cc_py_str_value(const json_t *v);
        char *out = cc_py_str_value(v);
        return out ? out : strdup("");
    }
}


/* Python str() rendering for JSON values (top-level string raw;
 * nested strings repr-quoted). Used by cc_str_arg. */
static void cc_pystr_append(char **buf, size_t *len, size_t *cap, const char *s) {
    size_t l = strlen(s);
    if (*len + l + 1 > *cap) {
        size_t nc = (*len + l + 1) * 2 + 64;
        char *nb = realloc(*buf, nc);
        if (!nb) return;
        *buf = nb;
        *cap = nc;
    }
    memcpy(*buf + *len, s, l);
    *len += l;
    (*buf)[*len] = '\0';
}

static void cc_pystr_into(const json_t *v, char **buf, size_t *len, size_t *cap, int nested) {
    if (!v || v->type == JSON_NULL) { cc_pystr_append(buf, len, cap, "None"); return; }
    switch (v->type) {
    case JSON_STRING: {
        const char *s = v->str_val ? v->str_val : "";
        if (!nested) { cc_pystr_append(buf, len, cap, s); return; }
        int has_sq = strchr(s, '\'') != NULL;
        int has_dq = strchr(s, '"') != NULL;
        char q = (has_sq && !has_dq) ? '"' : '\'';
        char tmp[2] = {q, '\0'};
        cc_pystr_append(buf, len, cap, tmp);
        for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
            unsigned char c = *p;
            if (c == (unsigned char)q || c == '\\') {
                char t2[3] = {'\\', (char)c, '\0'};
                cc_pystr_append(buf, len, cap, t2);
            } else if (c == '\n') cc_pystr_append(buf, len, cap, "\\n");
            else if (c == 13) cc_pystr_append(buf, len, cap, "\\r");
            else if (c == '\t') cc_pystr_append(buf, len, cap, "\\t");
            else if (c < 0x20 || c == 0x7f) {
                char t3[8];
                snprintf(t3, sizeof(t3), "\\x%02x", c);
                cc_pystr_append(buf, len, cap, t3);
            } else {
                char t4[2] = {(char)c, '\0'};
                cc_pystr_append(buf, len, cap, t4);
            }
        }
        cc_pystr_append(buf, len, cap, tmp);
        return;
    }
    case JSON_BOOL:
        cc_pystr_append(buf, len, cap, v->bool_val ? "True" : "False");
        return;
    case JSON_NUMBER: {
        char tmp[40];
        double d = v->num_val;
        if (d == (double)(long long)d)
            snprintf(tmp, sizeof(tmp), "%lld", (long long)d);
        else
            snprintf(tmp, sizeof(tmp), "%.15g", d);
        cc_pystr_append(buf, len, cap, tmp);
        return;
    }
    case JSON_ARRAY: {
        cc_pystr_append(buf, len, cap, "[");
        for (size_t i = 0; i < v->c.count; i++) {
            if (i) cc_pystr_append(buf, len, cap, ", ");
            cc_pystr_into(v->c.items[i], buf, len, cap, 1);
        }
        cc_pystr_append(buf, len, cap, "]");
        return;
    }
    case JSON_OBJECT: {
        cc_pystr_append(buf, len, cap, "{");
        for (size_t i = 0; i < v->c.count; i++) {
            const char *k = v->c.keys ? v->c.keys[i] : "";
            if (i) cc_pystr_append(buf, len, cap, ", ");
            json_t *keyv = json_string(k ? k : "");
            cc_pystr_into(keyv, buf, len, cap, 1);
            json_free(keyv);
            cc_pystr_append(buf, len, cap, ": ");
            cc_pystr_into(v->c.items[i], buf, len, cap, 1);
        }
        cc_pystr_append(buf, len, cap, "}");
        return;
    }
    }
}

char *cc_py_str_value(const json_t *v) {
    char *buf = malloc(64);
    if (!buf) return NULL;
    size_t len = 0, cap = 64;
    buf[0] = '\0';
    cc_pystr_into(v, &buf, &len, &cap, 0);
    return buf;
}

/* ── _summarize_tool_result_unguarded ─────────────────────────────────── */

/* PoP: extract_group @ agent/context_compressor.py:_summarize_tool_result_unguarded */
static const char *extract_group(const char *pattern, const char *text) {
    if (!text) return "?";
    hregex_t *re = regex_compile(pattern, 0);
    if (!re) return "?";
    regex_match_t *m = regex_search(re, text);
    const char *res = "?";
    char *owned = NULL;
    if (m && m->group_count >= 1 && m->groups[1]) {   /* group_count excludes group 0 */
        owned = strdup(m->groups[1]);   /* groups die with regex_match_free */
        res = owned;
    }
    regex_match_free(m);
    regex_free(re);
    return res ? res : "?";
}

char *cc_summarize_tool_result_unguarded(const char *tool_name,
                                         const char *tool_args,
                                         const char *tool_content) {
    if (!tool_name) tool_name = "";
    const char *args_str = tool_args ? tool_args : "";
    const char *content = tool_content ? tool_content : "";

    json_t *args = NULL;
    if (*args_str) {
        args = json_parse(args_str, NULL);
        if (args && args->type != JSON_OBJECT) {
            json_free(args);
            args = NULL;
        }
    }

    int content_len = (int)strlen(content);
    int line_count = 0;
    for (int i = 0; content[i]; i++)
        if (content[i] == '\n') line_count++;
    if (content_len > 0) line_count += 1;

    char *out = NULL;

    if (strcmp(tool_name, "terminal") == 0) {
        char *cmd = args ? cc_str_arg(args, "command", "") : strdup("");
        if(!cmd) return NULL;
        if ((int)strlen(cmd) > 80) { cmd[77] = '.'; cmd[78] = '.'; cmd[79] = '.'; cmd[80] = '\0'; }
        const char *exit_code = extract_group("\"exit_code\"\\s*:\\s*(-?\\d+)", content);
        size_t cap = strlen(cmd) + 64;
        out = malloc(cap);
        if(!out) return NULL;
        snprintf(out, cap, "[terminal] ran `%s` -> exit %s, %d lines output", cmd, exit_code, line_count);
        free(cmd);
    } else if (strcmp(tool_name, "read_file") == 0) {
        const char *path = args ? json_get_str(args, "path", "?") : "?";
        int offset = args ? (int)json_get_num(args, "offset", 1) : 1;
        size_t cap = strlen(path) + 64;
        out = malloc(cap);
        if(!out) return NULL;
        snprintf(out, cap, "[read_file] read %s from line %d (%d chars)", path, offset, content_len);
    } else if (strcmp(tool_name, "write_file") == 0) {
        const char *path = args ? json_get_str(args, "path", "?") : "?";
        const char *wc = args ? json_get_str(args, "content", NULL) : NULL;
        int written = 0;
        if (wc) {
            written = 1;
            for (const char *p = wc; *p; p++) if (*p == '\n') written++;
        }
        char wbuf[32];
        snprintf(wbuf, sizeof(wbuf), "%d", written);
        size_t cap = strlen(path) + 64;
        out = malloc(cap);
        if(!out) return NULL;
        snprintf(out, cap, "[write_file] wrote to %s (%s lines)", path, wc ? wbuf : "?");
    } else if (strcmp(tool_name, "search_files") == 0) {
        const char *pattern = args ? json_get_str(args, "pattern", "?") : "?";
        const char *path = args ? json_get_str(args, "path", ".") : ".";
        const char *target = args ? json_get_str(args, "target", "content") : "content";
        const char *count = extract_group("\"total_count\"\\s*:\\s*(\\d+)", content);
        size_t cap = strlen(pattern) + strlen(path) + strlen(target) + 64;
        out = malloc(cap);
        if(!out) return NULL;
        snprintf(out, cap, "[search_files] %s search for '%s' in %s -> %s matches",
                 target, pattern, path, count);
    } else {
        size_t cap = strlen(tool_name) + 64;
        out = malloc(cap);
        if(!out) return NULL;
        snprintf(out, cap, "[%s] completed (%d chars output)", tool_name, content_len);
    }

    if (args) json_free(args);
    return out ? out : strdup("");
}

/* ── resolve_model_threshold ──────────────────────────────────────────── */

/* PoP: cc_resolve_model_threshold @ agent/context_compressor.py:resolve_model_threshold */
double cc_resolve_model_threshold(const char *model,
                                  const char *const *threshold_keys,
                                  const double *threshold_vals,
                                  int threshold_count,
                                  double default_threshold) {
    if (!model || !*model || !threshold_keys || !threshold_vals || threshold_count <= 0)
        return default_threshold;
    const char *best_key = NULL;
    size_t best_len = 0;
    for (int i = 0; i < threshold_count; i++) {
        const char *key = threshold_keys[i];
        if (!key) continue;
        if (strstr(model, key) && strlen(key) > best_len) {
            best_key = key;
            best_len = strlen(key);
        }
    }
    if (best_key) {
        for (int i = 0; i < threshold_count; i++)
            if (threshold_keys[i] == best_key)
                return threshold_vals[i];
    }
    return default_threshold;
}

/* ── Runtime constant arrays (mirror Python module-level literals) ──────── */

/* PoP: (constants) @ agent/context_compressor.py:_HISTORICAL_SUMMARY_PREFIXES */
const char *cc_historical_summary_prefixes[] = {
#if CC_NUM_HISTORICAL_PREFIXES > 0
    CC_HISTORICAL_PREFIX_0,
#endif
#if CC_NUM_HISTORICAL_PREFIXES > 1
    CC_HISTORICAL_PREFIX_1,
#endif
#if CC_NUM_HISTORICAL_PREFIXES > 2
    CC_HISTORICAL_PREFIX_2,
#endif
#if CC_NUM_HISTORICAL_PREFIXES > 3
    CC_HISTORICAL_PREFIX_3,
#endif
#if CC_NUM_HISTORICAL_PREFIXES > 4
    CC_HISTORICAL_PREFIX_4,
#endif
};
const size_t cc_num_historical_prefixes = CC_NUM_HISTORICAL_PREFIXES;

/* PoP: (constants) @ agent/context_compressor.py:_IMAGE_PART_TYPES */
const char *cc_image_part_types[] = { "image_url", "input_image", "image" };
const size_t cc_num_image_part_types = 3;

/* ── _safe_int ─────────────────────────────────────────────────────────── */

/* PoP: cc_safe_int @ agent/context_compressor.py:_safe_int */
int cc_safe_int(const json_t *value, int *out) {
    if (!value || value->type == JSON_NULL) { if (out) *out = 0; return 0; }
    if (value->type == JSON_NUMBER) { if (out) *out = (int)value->num_val; return 1; }
    if (value->type == JSON_STRING) {
        const char *s = value->str_val;
        char *end = NULL;
        long v = strtol(s, &end, 10);
        if (end != s && *end == '\0') { if (out) *out = (int)v; return 1; }
    }
    if (out) *out = 0;
    return 0;
}

/* ── _skill_pruned_marker / _extract_pruned_skill_names ────────────────── */

/* PoP: cc_skill_pruned_marker @ agent/context_compressor.py:_skill_pruned_marker */
char *cc_skill_pruned_marker(const char *skill_name) {
    size_t need = strlen(CC_SKILL_PRUNED_MARKER_PREFIX) + strlen(skill_name) + 64;
    char *out = malloc(need);
    if (!out) return NULL;
    snprintf(out, need,
             "%s content lost in compression; reload with skill_view(name='%s')]",
             CC_SKILL_PRUNED_MARKER_PREFIX, skill_name ? skill_name : "");
    return out;
}

/* PoP: cc_extract_pruned_skill_names @ agent/context_compressor.py:_extract_pruned_skill_names */
int cc_extract_pruned_skill_names(const char *text, char **out_names, int *out_count, int limit) {
    if (!text || !out_names || !out_count) return 0;
    *out_count = 0;
    /* marker: "[SKILL_PRUNED: ... reload with skill_view(name='NAME')]" */
    hregex_t *re = regex_compile("\\[SKILL_PRUNED:[^]]*reload with skill_view\\(name='([^']+)'\\)\\]",
                                 0);
    if (!re) return 0;
    int count = 0;
    const char *p = text;
    regex_match_t *m;
    while (count < limit && (m = regex_search(re, p)) != NULL && m->matched) {
        /* group_count is never set by slermes_regex; check groups[1] directly */
        const char *name = (m->groups[1] != NULL) ? m->groups[1] : NULL;
        size_t match_len = m->groups[0] ? strlen(m->groups[0]) : 1;
        if (name) {
            int dup = 0;
            for (int i = 0; i < count; i++)
                if (strcmp(out_names[i], name) == 0) { dup = 1; break; }
            if (!dup) out_names[count++] = strdup(name);
        }
        regex_match_free(m);
        /* advance past this match (must use match_len saved before free) */
        p = p + match_len;
        if (*p == '\0') break;
    }
    regex_free(re);
    *out_count = count;
    return count;
}

/* ── _content_text_for_contains ────────────────────────────────────────── */

/* PoP: cc_content_text_for_contains @ agent/context_compressor.py:_content_text_for_contains */
char *cc_content_text_for_contains(const json_t *content) {
    if (!content) return strdup("");
    if (content->type == JSON_STRING) return strdup(content->str_val);
    if (content->type != JSON_ARRAY) return strdup("");
    /* join text parts + string parts */
    size_t cap = 1024, len = 0;
    char *out = malloc(cap);
    if (!out) return strdup("");
    out[0] = '\0';
    int n = (int)json_len(content);
    for (int i = 0; i < n; i++) {
        json_t *item = json_get(content, (size_t)i);
        const char *seg = NULL;
        if (item && item->type == JSON_STRING) seg = item->str_val;
        else if (item && item->type == JSON_OBJECT) {
            /* LIVE Python accepts ANY dict with a str "text" (no type filter). */
            const json_t *tv = json_obj_get(item, "text");
            if (tv && tv->type == JSON_STRING) seg = tv->str_val;
        }
        /* LIVE: "\n".join(part for part in parts if part) — skip empties,
         * join with '\n' separators. */
        if (!seg || !*seg) continue;
        if (len > 0) {
            if (len + 1 >= cap) { cap = (len + 2) * 2; char *n2 = realloc(out, cap); if (!n2) { free(out); return strdup(""); } out = n2; }
            out[len++] = '\n';
            out[len] = '\0';
        }
        size_t need = len + strlen(seg) + 1;
        if (need > cap) { cap = need * 2; char *n2 = realloc(out, cap); if (!n2) { free(out); return strdup(""); } out = n2; }
        memcpy(out + len, seg, strlen(seg));
        len += strlen(seg);
        out[len] = '\0';
    }
    return out;
}

/* ── _content_length_for_budget ────────────────────────────────────────── */

/* PoP: cc_content_length_for_budget @ agent/context_compressor.py:_content_length_for_budget */
int cc_content_length_for_budget(const json_t *raw_content) {
    if (!raw_content) return 0;
    /* LIVE Python uses len(str(raw_content or "")): a JSON null becomes the empty string, so it
     * contributes 0. Serializing it would say "null" and charge 4 characters. */
    if (raw_content->type == JSON_NULL) return 0;
    if (raw_content->type == JSON_STRING) return (int)strlen(raw_content->str_val);
    if (raw_content->type != JSON_ARRAY) {
        /* KNOWN DIVERGENCE, not fixed: Python measures len(str(raw_content or "")) -- the REPR -- for
         * anything that is neither a string nor a list. A dict {"a": 1} therefore costs 8 there
         * ("{'a': 1}", single quotes and ", "/": " separators) and 7 here (compact JSON). Reproducing
         * CPython's repr is a whole formatter for a path that real message content never takes (content
         * is a string or a parts list), so this is documented instead of half-implemented. Everything
         * above -- strings, text parts, image parts, null -- matches Python exactly. */
        char *s = json_serialize(raw_content);
        int r = s ? (int)strlen(s) : 0;
        free(s);
        return r;
    }
    int total = 0;
    int n = (int)json_len(raw_content);
    for (int i = 0; i < n; i++) {
        json_t *p = json_get(raw_content, (size_t)i);
        if (!p) continue;
        if (p->type == JSON_STRING) { total += (int)strlen(p->str_val); continue; }
        if (p->type != JSON_OBJECT) { char *s = json_serialize(p); int r = s?(int)strlen(s):0; free(s); total += r; continue; }
        const char *ptype = json_get_str(p, "type", "");
        int is_img = 0;
        for (size_t k = 0; k < cc_num_image_part_types; k++)
            if (strcmp(ptype, cc_image_part_types[k]) == 0) { is_img = 1; break; }
        if (is_img) {
            /* LIVE Python: current_image_token_cost() * _CHARS_PER_TOKEN -- a LEARNED per-image price,
             * not a constant. The old CC_IMAGE_CHAR_EQUIVALENT was 6400 while the live product is
             * 1500 * 4 = 6000, so every image over-counted its budget by 400 chars and compaction
             * triggered earlier than Python intends -- and the gap would widen as learning updates the
             * cost. The ported accessor carries the same DEFAULT_COST as Python (1500). */
            json_t *_ic = w8_imagetoken_c457d3_current(NULL);
            double _per = (_ic && _ic->type == JSON_NUMBER) ? _ic->num_val : 1500.0;
            total += (int)(_per * CC_CHARS_PER_TOKEN);
            if (_ic) json_free(_ic);
        }
        else total += (int)strlen(json_get_str(p, "text", ""));
    }
    return total;
}

/* ── _is_image_part / _content_has_images / _strip_images_from_content ─── */

/* PoP: cc_is_image_part @ agent/context_compressor.py:_is_image_part */
int cc_is_image_part(const json_t *part) {
    if (!part || part->type != JSON_OBJECT) return 0;
    const char *t = json_get_str(part, "type", "");
    for (size_t k = 0; k < cc_num_image_part_types; k++)
        if (strcmp(t, cc_image_part_types[k]) == 0) return 1;
    return 0;
}

/* PoP: cc_content_has_images @ agent/context_compressor.py:_content_has_images */
int cc_content_has_images(const json_t *content) {
    if (!content || content->type != JSON_ARRAY) return 0;
    int n = (int)json_len(content);
    for (int i = 0; i < n; i++)
        if (cc_is_image_part(json_get(content, (size_t)i))) return 1;
    return 0;
}

/* PoP: cc_strip_images_from_content @ agent/context_compressor.py:_strip_images_from_content */
json_t *cc_strip_images_from_content(const json_t *content) {
    if (!content || content->type != JSON_ARRAY) return (json_t *)content;
    int n = (int)json_len(content);
    int has = 0;
    for (int i = 0; i < n; i++)
        if (cc_is_image_part(json_get(content, (size_t)i))) { has = 1; break; }
    if (!has) return (json_t *)content;
    json_t *out = json_array();
    for (int i = 0; i < n; i++) {
        json_t *p = json_get(content, (size_t)i);
        if (cc_is_image_part(p)) {
            json_t *ph = json_object();
            json_set(ph, "type", json_string("text"));
            json_set(ph, "text", json_string("[Attached image — stripped after compression]"));
            json_append(out, ph);
        } else {
            json_append(out, json_copy(p));
        }
    }
    return out;
}

/* ── _starts_with_summary_prefix / _strip_summary_prefix / _with_summary_prefix ─ */

/* PoP: cc_starts_with_summary_prefix @ agent/context_compressor.py:_starts_with_summary_prefix */
int cc_starts_with_summary_prefix(const char *text) {
    if (!text) return 0;
    if (strncmp(text, CC_SUMMARY_PREFIX, strlen(CC_SUMMARY_PREFIX)) == 0) return 1;
    if (strncmp(text, CC_LEGACY_SUMMARY_PREFIX, strlen(CC_LEGACY_SUMMARY_PREFIX)) == 0) return 1;
    for (size_t i = 0; i < cc_num_historical_prefixes; i++)
        if (strncmp(text, cc_historical_summary_prefixes[i],
                    strlen(cc_historical_summary_prefixes[i])) == 0) return 1;
    return 0;
}

/* PoP: cc_strip_summary_prefix @ agent/context_compressor.py:_strip_summary_prefix */
char *cc_strip_summary_prefix(const char *summary) {
    if (!summary) return strdup("");
    char *text = strdup(summary);
    if (!text) return NULL;
    /* strip leading whitespace */
    char *s = text;
    while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r') s++;
    /* merged-summary delimiter: keep only content after it */
    char *delim = strstr(s, CC_MERGED_SUMMARY_DELIMITER);
    if (delim) {
        s = delim + strlen(CC_MERGED_SUMMARY_DELIMITER);
        while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r') s++;
    }
    /* strip any known prefix (current/legacy/historical) */
    const char *prefixes[CC_NUM_HISTORICAL_PREFIXES + 3];
    prefixes[0] = CC_SUMMARY_PREFIX;
    prefixes[1] = CC_LEGACY_SUMMARY_PREFIX;
    for (size_t i = 0; i < cc_num_historical_prefixes; i++)
        prefixes[2 + i] = cc_historical_summary_prefixes[i];
    /* _HANDOFF_MARKER_PREFIX: bare marker last (paraphrased echo) */
    prefixes[2 + cc_num_historical_prefixes] =
        "[CONTEXT COMPACTION \342\200\224 REFERENCE ONLY]";
    for (int i = 0; i < (int)(cc_num_historical_prefixes + 3); i++) {
        size_t pl = strlen(prefixes[i]);
        if (strncmp(s, prefixes[i], pl) == 0) {
            s += pl;
            while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r') s++;
            break;
        }
    }
    /* strip end marker */
    char *em = strstr(s, CC_SUMMARY_END_MARKER);
    if (em) { *em = '\0'; }
    /* trim trailing whitespace */
    size_t L = strlen(s);
    while (L > 0 && (s[L-1]==' '||s[L-1]=='\t'||s[L-1]=='\n'||s[L-1]=='\r')) s[--L]='\0';
    char *res = strdup(s);
    free(text);
    return res;
}

/* PoP: cc_with_summary_prefix @ agent/context_compressor.py:_with_summary_prefix */
char *cc_with_summary_prefix(const char *summary) {
    char *body = cc_strip_summary_prefix(summary);
    if (!body || *body == '\0') {
        free(body);
        return strdup(CC_SUMMARY_PREFIX);
    }
    size_t need = strlen(CC_SUMMARY_PREFIX) + strlen(body) + 2;
    char *out = malloc(need);
    if(!out) return NULL;
    snprintf(out, need, "%s\n%s", CC_SUMMARY_PREFIX, body);
    free(body);
    return out;
}

/* ── _get_tool_call_id ─────────────────────────────────────────────────── */

/* PoP: cc_get_tool_call_id @ agent/context_compressor.py:_extract_tool_call_id */
const char *cc_get_tool_call_id(const json_t *tool_call) {
    if (!tool_call || tool_call->type != JSON_OBJECT) return "";
    return json_get_str(tool_call, "id", "");
}

/* PoP: cc_get_tool_call_id_by_tc @ agent/context_compressor.py:_get_tool_call_id */
/* Returns a NEW stripped string: (call_id or id or "").strip().
 * Caller frees. Falls back to a thread-local buffer when the
 * borrowed id needs no strip copy -- no: always allocates. */
char *cc_get_tool_call_id_by_tc2(const json_t *tc) {
    const char *v = "";
    if (tc && tc->type == JSON_OBJECT) {
        v = json_get_str(tc, "call_id", "");
        if (!v || !*v) v = json_get_str(tc, "id", "");
    }
    if (!v) v = "";
    while (*v == ' ' || *v == '\t' || *v == '\n' || *v == 13 || *v == 11 || *v == 12) v++;
    size_t len = strlen(v);
    while (len > 0 && (v[len-1] == ' ' || v[len-1] == '\t' || v[len-1] == '\n' ||
                      v[len-1] == 13 || v[len-1] == 11 || v[len-1] == 12))
        len--;
    char *out = malloc(len + 1);
    if (!out) return NULL;
    memcpy(out, v, len);
    out[len] = '\0';
    return out;
}

const char *cc_get_tool_call_id_by_tc(const json_t *tc) {
    /* legacy borrowed-pointer wrapper (unstripped); prefer _by_tc2 */
    if (!tc || tc->type != JSON_OBJECT) return "";
    const char *v = json_get_str(tc, "call_id", "");
    if (v && *v) return v;
    return json_get_str(tc, "id", "");
}

/* ── summary-content classification family ─────────────────────────────── */

/* PoP: cc_has_compressed_summary_metadata @ agent/context_compressor.py:_has_compressed_summary_metadata */
int cc_has_compressed_summary_metadata(const json_t *message) {
    if (!message || message->type != JSON_OBJECT) return 0;
    json_t *v = json_obj_get(message, CC_COMPRESSED_SUMMARY_METADATA_KEY);
    if (!v || v->type == JSON_NULL) return 0;
    /* Python bool(message.get(KEY)): full truthiness. */
    switch (v->type) {
    case JSON_BOOL: return v->bool_val ? 1 : 0;
    case JSON_NUMBER: return v->num_val != 0.0 ? 1 : 0;
    case JSON_STRING: return (v->str_val && v->str_val[0] != '\0') ? 1 : 0;
    case JSON_ARRAY: return json_array_size(v) > 0 ? 1 : 0;
    case JSON_OBJECT: return json_object_size(v) > 0 ? 1 : 0;
    }
    return 0;
}

/* PoP: cc_validate_summary_user_provenance @ agent/context_compressor.py:_validate_summary_user_provenance */
/* Returns 0 when provenance is acceptable, 1 when Python would
 * raise RuntimeError (invented user attribution). Mirrors
 * _HISTORICAL_TASK_SECTION_RE search + sentinel comparison +
 * "User asked:" scan. */
static int cc_is_ws(unsigned char c) {
    return c == ' ' || c == 9 || c == 10 || c == 13 || c == 11 || c == 12;
}

int cc_validate_summary_user_provenance(const char *summary, int has_user_turn) {
    if (has_user_turn) return 0;
    if (!summary) summary = "";
    static const char NO_USER_SENTINEL[] =
        "None. This session contains no user-authored turns.";
    /* task_snapshot: section after first '\n' of the regex match,
     * stripped; "" when no section matches. */
    char snap[8192];
    snap[0] = '\0';
    const char *headers[2] = { "## Historical Task Snapshot", "## Active Task" };
    const char *match_start = NULL;
    const char *hdr_end = NULL;
    for (int h = 0; h < 2; h++) {
        size_t hl = strlen(headers[h]);
        const char *p = summary;
        while ((p = strstr(p, headers[h])) != NULL) {
            if (p == summary || p[-1] == '\n') { match_start = p; hdr_end = p + hl; break; }
            p++;
        }
        if (match_start) break;
    }
    if (match_start) {
        /* \s*\n after header: whitespace run containing a newline. */
        const char *q = hdr_end;
        int saw_nl = 0;
        while (*q && cc_is_ws((unsigned char)*q)) {
            if (*q == '\n') saw_nl = 1;
            q++;
        }
        if (saw_nl) {
            /* section end: next line starting with "## " or EOS */
            const char *end = q;
            while (*end) {
                const char *nl = strchr(end, '\n');
                if (!nl) { end += strlen(end); break; }
                if (strncmp(nl + 1, "## ", 3) == 0) { end = nl + 1; break; }
                end = nl + 1;
            }
            /* group(0) = match_start..end; snapshot = after its
             * first '\n', stripped. */
            const char *body = strchr(match_start, '\n');
            body = body ? body + 1 : end;
            if (body > end) body = end;
            while (body < end && cc_is_ws((unsigned char)*body)) body++;
            const char *bend = end;
            while (bend > body && cc_is_ws((unsigned char)bend[-1])) bend--;
            size_t n = (size_t)(bend - body);
            if (n >= sizeof(snap)) n = sizeof(snap) - 1;
            memcpy(snap, body, n);
            snap[n] = '\0';
        }
    }
    int snapshot_ok = strcmp(snap, NO_USER_SENTINEL) == 0;
    /* \bUser\s+asked\s*: case-insensitive */
    int user_asked = 0;
    for (const char *p = summary; *p; p++) {
        if ((p == summary || !(isalnum((unsigned char)p[-1]) || p[-1] == '_')) &&
            (p[0] == 'U' || p[0] == 'u') && (p[1] == 's' || p[1] == 'S') &&
            (p[2] == 'e' || p[2] == 'E') && (p[3] == 'r' || p[3] == 'R')) {
            const char *q = p + 4;
            if (!cc_is_ws((unsigned char)*q)) continue;
            while (cc_is_ws((unsigned char)*q)) q++;
            if (!((q[0] == 'a' || q[0] == 'A') && (q[1] == 's' || q[1] == 'S') &&
                  (q[2] == 'k' || q[2] == 'K') && (q[3] == 'e' || q[3] == 'E')))
                continue;
            q += 4;
            if (!cc_is_ws((unsigned char)*q)) continue;
            while (cc_is_ws((unsigned char)*q)) q++;
            if (*q == ':') { user_asked = 1; break; }
        }
    }
    if (!snapshot_ok || user_asked) return 1;
    return 0;
}

/* PoP: cc_update_from_response @ agent/context_compressor.py:update_from_response */
/* State-mutation semantics on a json_t state object:
 * last_prompt/completion/total from usage (defaults 0/0/sum),
 * _apply_real_prompt_verdict (real-token latch, verdict records),
 * then both verify flags cleared. _record_ineffective_compression_
 * verdict's durable-persist seam is inert here (attr set only). */
void cc_update_from_response_state(json_t *state, const json_t *usage) {
    if (!state || state->type != JSON_OBJECT) return;
    extern void cc_state_set_num(json_t *state, const char *key, double val);
    double prompt = 0.0, completion = 0.0, total;
    const json_t *v;
    if (usage && usage->type == JSON_OBJECT) {
        v = json_obj_get(usage, "prompt_tokens");
        if (v && v->type == JSON_NUMBER) prompt = v->num_val;
        v = json_obj_get(usage, "completion_tokens");
        if (v && v->type == JSON_NUMBER) completion = v->num_val;
    }
    cc_state_set_num(state, "last_prompt_tokens", prompt);
    cc_state_set_num(state, "last_completion_tokens", completion);
    total = prompt + completion;
    if (usage && usage->type == JSON_OBJECT) {
        v = json_obj_get(usage, "total_tokens");
        if (v && v->type == JSON_NUMBER) total = v->num_val;
    }
    cc_state_set_num(state, "last_total_tokens", total);
    /* _apply_real_prompt_verdict */
    if (prompt > 0) {
        cc_state_set_num(state, "last_real_prompt_tokens", prompt);
        json_set(state, "_provider_omits_usage", json_bool(false));
        double threshold = json_number_value(
            (json_obj_get(state, "threshold_tokens") &&
             json_obj_get(state, "threshold_tokens")->type == JSON_NUMBER)
                ? json_obj_get(state, "threshold_tokens")
                : NULL);
        /* cc_state_num equivalent inline (NULL-safe above via ?: value 0) */
        if (prompt < threshold) {
            cc_state_set_num(state, "_ineffective_compression_count", 0.0);
        }
        const json_t *vf = json_obj_get(state, "_verify_compaction_cleared_threshold");
        int verify = (vf && vf->type == JSON_BOOL && vf->bool_val);
        if (verify) {
            if (prompt >= threshold) {
                const json_t *cv = json_obj_get(state, "_ineffective_compression_count");
                double cur = (cv && cv->type == JSON_NUMBER) ? cv->num_val : 0.0;
                cc_state_set_num(state, "_ineffective_compression_count", cur + 1.0);
            } else {
                cc_state_set_num(state, "_ineffective_compression_count", 0.0);
            }
        }
    }
    json_set(state, "_verify_compaction_cleared_threshold", json_bool(false));
    json_set(state, "awaiting_real_usage_after_compression", json_bool(false));
}

/* ── _latest_user_task_snapshot composition ────────────────────────────── */

extern bool cc_is_real_user_message(const json_t *message);
extern char *w10_compression_8beba6_elide(const char *text, long long limit);
extern char *extract_user_instruction_from_skill_message(const char *content);

static char *cc_dup_range(const char *b, const char *e) {
    size_t n = (size_t)(e - b);
    char *s = malloc(n + 1);
    if (!s) return NULL;
    memcpy(s, b, n);
    s[n] = '\0';
    return s;
}

static char *cc_strip_dup(const char *s) {
    if (!s) return strdup("");
    while (*s && cc_is_ws((unsigned char)*s)) s++;
    const char *e = s + strlen(s);
    while (e > s && cc_is_ws((unsigned char)e[-1])) e--;
    return cc_dup_range(s, e);
}

/* Python " ".join(text.split()) */
static char *cc_collapse_ws(const char *s) {
    char *out = malloc(strlen(s) + 1);
    if (!out) return NULL;
    size_t oi = 0;
    int in_ws = 1, started = 0;
    for (const char *p = s; *p; p++) {
        if (cc_is_ws((unsigned char)*p)) { in_ws = 1; continue; }
        if (in_ws && started) out[oi++] = ' ';
        in_ws = 0;
        started = 1;
        out[oi++] = *p;
    }
    out[oi] = '\0';
    return out;
}

/* Python repr(str) for ASCII/UTF-8 text: single quotes preferred,
 * double when text has ' but not "; escapes \\, quote, \n 
 \t and
 * control bytes <0x20 / ==0x7f as \xNN. Bytes >=0x80 pass through
 * (assumes valid UTF-8 printable). */
static char *cc_py_repr(const char *s) {
    int has_sq = strchr(s, '\'') != NULL;
    int has_dq = strchr(s, '"') != NULL;
    char quote = (has_sq && !has_dq) ? '"' : '\'';
    size_t cap = strlen(s) * 4 + 3;
    char *out = malloc(cap);
    if (!out) return NULL;
    size_t oi = 0;
    out[oi++] = quote;
    for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
        unsigned char c = *p;
        if (c == (unsigned char)quote || c == '\\') {
            out[oi++] = '\\';
            out[oi++] = (char)c;
        } else if (c == '\n') { out[oi++] = '\\'; out[oi++] = 'n'; }
        else if (c == 13) { out[oi++] = '\\'; out[oi++] = 'r'; }
        else if (c == '\t') { out[oi++] = '\\'; out[oi++] = 't'; }
        else if (c < 0x20 || c == 0x7f) {
            int w = snprintf(out + oi, cap - oi, "\\x%02x", c);
            oi += (size_t)w;
        } else {
            out[oi++] = (char)c;
        }
    }
    out[oi++] = quote;
    out[oi] = '\0';
    return out;
}

/* skills_loaded_by_scaffold non-empty predicate (session_rules/
 * skill_commands semantics). */
static int cc_skills_loaded_nonempty(const char *content) {
    static const char AUTO_PREFIX[] = "[IMPORTANT: The \"";
    static const char INVOCATION_PREFIX[] = "[IMPORTANT: The user has invoked the ";
    size_t apl = strlen(AUTO_PREFIX);
    if (strncmp(content, AUTO_PREFIX, apl) == 0) {
        const char *q = strchr(content + apl, '"');
        if (!q) return 0;
        static const char SUFFIX[] =
            "\" skill is auto-loaded. Follow its instructions for this session.]";
        return strncmp(q, SUFFIX, strlen(SUFFIX)) == 0 &&
               q[1 + strlen(SUFFIX) - 1] == ']';
    }
    if (strncmp(content, INVOCATION_PREFIX, strlen(INVOCATION_PREFIX)) != 0)
        return 0;
    const char *nl = strchr(content, '\n');
    size_t hlen = nl ? (size_t)(nl - content) : strlen(content);
    /* bundle marker in header? */
    static const char BUNDLE_MARKER[] = " skill bundle,";
    int is_bundle = 0;
    for (size_t i = 0; i + strlen(BUNDLE_MARKER) <= hlen; i++) {
        if (strncmp(content + i, BUNDLE_MARKER, strlen(BUNDLE_MARKER)) == 0) {
            is_bundle = 1;
            break;
        }
    }
    if (is_bundle) {
        /* ^Skills loaded: (.+)$ multiline */
        const char *p = content;
        while (p) {
            if (strncmp(p, "Skills loaded: ", 15) == 0) {
                const char *e = strchr(p, '\n');
                size_t len = e ? (size_t)(e - p) : strlen(p);
                /* any non-empty comma-separated stripped name */
                for (size_t j = 15; j < len; j++) {
                    if (!cc_is_ws((unsigned char)p[j]) && p[j] != ',') {
                        /* ensure a name token exists (strip per part) */
                        const char *parts = p + 15;
                        const char *pe = p + len;
                        while (parts < pe) {
                            const char *comma = memchr(parts, ',', (size_t)(pe - parts));
                            const char *end = comma ? comma : pe;
                            const char *b = parts, *en = end;
                            while (b < en && cc_is_ws((unsigned char)*b)) b++;
                            while (en > b && cc_is_ws((unsigned char)en[-1])) en--;
                            if (en > b) return 1;
                            if (!comma) break;
                            parts = comma + 1;
                        }
                        return 0;
                    }
                }
                return 0;
            }
            p = nl ? strchr(p, '\n') : NULL;
            if (p) p++;
            nl = p ? strchr(p, '\n') : NULL;
        }
        return 0;
    }
    /* single skill: header endswith marker + name match non-empty */
    static const char SINGLE_MARKER[] = "The full skill content is loaded below.]";
    if (hlen < strlen(SINGLE_MARKER) ||
        strncmp(content + hlen - strlen(SINGLE_MARKER), SINGLE_MARKER,
                strlen(SINGLE_MARKER)) != 0)
        return 0;
    const char *after = content + strlen(INVOCATION_PREFIX);
    if (*after != '"') return 0;
    const char *close = strchr(after + 1, '"');
    return close && close > after + 1;
}

/* describe_skill_invocation(content, separator=" ") semantics
 * (session_rules.turns), incl. the auto-load typed-tail arm.
 * Returns NULL when not scaffolding. */
static char *cc_describe_typed(const char *content) {
    static const char AUTO_PREFIX[] = "[IMPORTANT: The \"";
    static const char INVOCATION_PREFIX[] = "[IMPORTANT: The user has invoked the ";
    if (strncmp(content, AUTO_PREFIX, strlen(AUTO_PREFIX)) == 0) {
        const char *nm = content + strlen(AUTO_PREFIX);
        const char *close = strchr(nm, '"');
        char *name = close ? cc_dup_range(nm, close) : strdup("");
        static const char FOOTER_END[] =
            "then run them with the terminal tool using the absolute path.";
        const char *tail = "";
        const char *ftr = NULL;
        for (const char *p = content; (p = strstr(p, FOOTER_END)) != NULL; p++)
            ftr = p;
        char *result = NULL;
        if (ftr) {
            tail = ftr + strlen(FOOTER_END);
            while (cc_is_ws((unsigned char)*tail)) tail++;
            /* trailing block ends */
            static const char *starts[3] = {
                "[Skill config (", "[Skill setup note: ",
                "[This skill has supporting files" };
            static const char *ends[3] = { "\n]", "]\n\n", "/scripts/foo.js`)." };
            for (;;) {
                int cut_done = 0;
                for (int i = 0; i < 3; i++) {
                    if (strncmp(tail, starts[i], strlen(starts[i])) == 0) {
                        const char *cut = strstr(tail, ends[i]);
                        if (cut) {
                            tail = cut + strlen(ends[i]);
                            while (cc_is_ws((unsigned char)*tail)) tail++;
                        } else {
                            tail = tail + strlen(tail);
                        }
                        cut_done = 1;
                        break;
                    }
                }
                if (!cut_done) break;
            }
            char *stripped = cc_strip_dup(tail);
            if (stripped && stripped[0]) {
                result = cc_collapse_ws(stripped);
            }
            free(stripped);
        }
        if (!result) {
            if (name && name[0]) {
                size_t need = strlen(name) + 2;
                result = malloc(need);
                if (result) snprintf(result, need, "/%s", name);
            }
        }
        free(name);
        return result;
    }
    if (strncmp(content, INVOCATION_PREFIX, strlen(INVOCATION_PREFIX)) != 0)
        return NULL;
    const char *after = content + strlen(INVOCATION_PREFIX);
    char *name = strdup("");
    if (*after == '"') {
        const char *close = strchr(after + 1, '"');
        if (close) {
            free(name);
            name = cc_strip_dup(cc_dup_range(after + 1, close));
            /* cc_strip_dup of temp: leak-free path below handles */
        }
    }
    char *instruction = extract_user_instruction_from_skill_message(content);
    char *result = NULL;
    if (instruction && strcmp(instruction, content) != 0) {
        /* keep side before excerpt joint (0x1e), collapse ws */
        char *joint = strchr(instruction, 30);
        if (joint) *joint = '\0';
        char *collapsed = cc_collapse_ws(instruction);
        if (collapsed && collapsed[0]) {
            if (name && name[0]) {
                const char *label_start = name[0] == '/' ? name : NULL;
                size_t need = strlen(name) + strlen(collapsed) + 3;
                result = malloc(need);
                if (result) {
                    if (label_start)
                        snprintf(result, need, "%s %s", name, collapsed);
                    else
                        snprintf(result, need, "/%s %s", name, collapsed);
                }
            } else {
                result = collapsed;
                collapsed = NULL;
            }
        }
        free(collapsed);
    }
    if (!result && name && name[0]) {
        size_t need = strlen(name) + 2;
        result = malloc(need);
        if (result) {
            if (name[0] == '/') snprintf(result, need, "%s", name);
            else snprintf(result, need, "/%s", name);
        }
    }
    free(instruction);
    free(name);
    return result;
}

/* _typed_user_text */
static char *cc_typed_user_text(const char *content) {
    if (cc_skills_loaded_nonempty(content)) {
        char *d = cc_describe_typed(content);
        if (d) return d;
        return strdup("");
    }
    return strdup(content);
}

/* _authored_request_text: restated (after last replay header,
 * stripped) minus gateway reply pointer at string start, stripped. */
static char *cc_authored_request_text(const json_t *content) {
    char *ctext = cc_content_text_for_contains(content);
    char *text = cc_strip_dup(ctext);
    free(ctext);
    static const char REPLAY_HEADER[] =
        "[STILL IN PROGRESS \xE2\x80\x94 this is the active request, "
        "restated after the compaction boundary because it was not "
        "finished yet. Continue it; do not start over.]";
    const char *found = NULL;
    for (const char *p = text; (p = strstr(p, REPLAY_HEADER)) != NULL; p++)
        found = p;
    if (found) {
        char *after = cc_strip_dup(found + strlen(REPLAY_HEADER));
        free(text);
        text = after;
    }
    /* reply pointer sub (anchored) */
    const char *q = text;
    static const char TRIGGER_OPEN[] = "[Triggering message id: ";
    if (strncmp(q, TRIGGER_OPEN, strlen(TRIGGER_OPEN)) == 0) {
        const char *eol = strstr(q, "]\n\n");
        if (eol) q = eol + 3;
    }
    static const char REPLY_OPEN[] = "[Replying to";
    if (strncmp(q, REPLY_OPEN, strlen(REPLY_OPEN)) == 0) {
        const char *p = q + strlen(REPLY_OPEN);
        static const char ALT1[] = " your previous message";
        static const char ALT2[] = " an earlier scheduled cron delivery (";
        if (strncmp(p, ALT1, strlen(ALT1)) == 0) {
            p += strlen(ALT1);
        } else if (strncmp(p, ALT2, strlen(ALT2)) == 0) {
            const char *close = strchr(p + strlen(ALT2), ')');
            if (close && close[1] == '\n') p = close + 1;
        }
        if (strncmp(p, ": \"", 3) == 0) {
            const char *end = strstr(p + 3, "\"]\n\n");
            if (end) {
                char *stripped = cc_strip_dup(end + 4);
                free(text);
                return stripped;
            }
        }
    }
    char *stripped = cc_strip_dup(text);
    free(text);
    return stripped;
}

/* PoP: cc_latest_user_task_snapshot @ agent/context_compressor.py:_latest_user_task_snapshot */
/* Returns a NEW string, or NULL (Python None). Length checks use
 * byte length; Python uses codepoint length (equal for ASCII). */
char *cc_latest_user_task_snapshot(const json_t *messages) {
    if (!messages || messages->type != JSON_ARRAY) return NULL;
    static const char PREFIX[] =
        "User asked (deterministic, from compacted turns): ";
    static const char SUFFIX[] =
        "\nHistorical only; newer protected-tail messages after this summary win.";
    long n = json_array_size(messages);
    for (long i = n - 1; i >= 0; i--) {
        const json_t *msg = json_array_get(messages, i);
        if (!msg || msg->type != JSON_OBJECT) continue;
        const json_t *role = json_obj_get(msg, "role");
        if (!role || role->type != JSON_STRING ||
            strcmp(role->str_val, "user") != 0)
            continue;
        if (!cc_is_real_user_message(msg)) continue;
        const json_t *content = json_obj_get(msg, "content");
        char *ctext = cc_content_text_for_contains(content);
        char *typed = cc_typed_user_text(ctext);
        free(ctext);
        char *stripped = cc_strip_dup(typed);
        free(typed);
        char *text = cc_redact_compaction_text(stripped);
        free(stripped);
        if (!text || !text[0]) { free(text); continue; }
        if (strlen(text) > 1400) {
            char *authored = cc_authored_request_text(content);
            char *redacted = authored ? cc_redact_compaction_text(authored) : NULL;
            free(authored);
            if (redacted && redacted[0]) {
                free(text);
                text = redacted;
            } else {
                free(redacted);
            }
        }
        char *collapsed = cc_collapse_ws(text);
        free(text);
        text = collapsed;
        char *rendered;
        if (strlen(text) <= 1400) {
            rendered = cc_py_repr(text);
        } else {
            char *reprd = cc_py_repr(text);
            rendered = reprd ? w10_compression_8beba6_elide(reprd, 1400) : NULL;
            free(reprd);
        }
        free(text);
        if (!rendered) return NULL;
        size_t need = strlen(PREFIX) + strlen(rendered) + strlen(SUFFIX) + 1;
        char *out = malloc(need);
        if (!out) { free(rendered); return NULL; }
        snprintf(out, need, "%s%s%s", PREFIX, rendered, SUFFIX);
        free(rendered);
        return out;
    }
    return NULL;
}

/* ── #132934: a handoff the model PARAPHRASED behind the bracketed marker ────────────────────────────────
 * session_rules/turns.py:520-545. The marker alone is not enough (a reply may quote it while discussing
 * compaction), so the opening window must carry compaction vocabulary AND the body must keep a task section. */
/* Literal brackets, not \x5B/\x5D: a hex escape is greedy and \x5BCONTEXT would read C as a hex digit. */
#define CC_HANDOFF_MARKER "[" "CONTEXT COMPACTION " "\xE2\x80\x94" " REFERENCE ONLY" "]"
#define CC_PARAPHRASED_WINDOW 400

static size_t cc_window_end_bytes(const char *s, size_t start, size_t chars) {
    size_t i = start, n = 0;
    while (s[i] && n < chars) {
        unsigned char ch = (unsigned char)s[i];
        size_t step = (ch < 0x80) ? 1 : (ch >> 5) == 0x6 ? 2 : (ch >> 4) == 0xE ? 3 : (ch >> 3) == 0x1E ? 4 : 1;
        i += step;
        n++;
    }
    return i;
}

static int cc_contains_ci(const char *hay, size_t len, const char *needle) {
    size_t nl = strlen(needle);
    if (!nl || len < nl) return 0;
    for (size_t i = 0; i + nl <= len; i++) {
        size_t j = 0;
        while (j < nl && tolower((unsigned char)hay[i + j]) == tolower((unsigned char)needle[j])) j++;
        if (j == nl) return 1;
    }
    return 0;
}

/* _HISTORICAL_TASK_SECTION_RE = (?ms)^(?:## Historical Task Snapshot|## Active Task)\s*\n.*?(?=^## |\Z)
 * With DOTALL the lazy body can always run to the end of the string, so `search` reduces to: some line starts with
 * one of the two headings (followed by optional trailing spaces and a newline). */
static int cc_has_task_section(const char *text) {
    static const char *const HEADS[] = {"## Historical Task Snapshot", "## Active Task"};
    const char *p = text;
    while (p && *p) {
        for (size_t h = 0; h < sizeof(HEADS) / sizeof(*HEADS); h++) {
            size_t hl = strlen(HEADS[h]);
            if (strncmp(p, HEADS[h], hl) == 0) {
                const char *q = p + hl;
                while (*q && *q != '\n' && isspace((unsigned char)*q)) q++;
                if (*q == '\n') return 1;
            }
        }
        const char *nl = strchr(p, '\n');
        if (!nl) break;
        p = nl + 1;
    }
    return 0;
}

int cc_is_paraphrased_handoff_head(const char *text) {
    if (!text) return 0;
    size_t ml = strlen(CC_HANDOFF_MARKER);
    if (strncmp(text, CC_HANDOFF_MARKER, ml) != 0) return 0;
    size_t end = cc_window_end_bytes(text, ml, CC_PARAPHRASED_WINDOW);
    int vocab = cc_contains_ci(text + ml, end - ml, "compacted") || cc_contains_ci(text + ml, end - ml, "handoff");
    return vocab && cc_has_task_section(text);
}

/* Only a finished assistant TEXT reply can be a paraphrased handoff echo (turns.py:597-603). A user may paste the
 * marker, and an assistant row that issued tool calls is live work: classifying it as a handoff orphans its results. */
static int cc_may_carry_paraphrased_handoff(const json_t *message) {
    if (!message || message->type != JSON_OBJECT) return 0;
    const char *role = json_get_str(message, "role", NULL);
    if (!role || strcmp(role, "assistant") != 0) return 0;
    json_t *tc = json_obj_get(message, "tool_calls");
    return !(tc && tc->type != JSON_NULL && !(tc->type == JSON_BOOL && !tc->bool_val) &&
             !(tc->type == JSON_ARRAY && json_len(tc) == 0));
}

/* PoP: cc_is_context_summary_content @ agent/context_compressor.py:_is_context_summary_content */
int cc_is_context_summary_content(const json_t *content) {
    return cc_classify_summary_content(content) != NULL;
}

/* PoP: cc_classify_summary_content @ agent/context_compressor.py:classify_summary_content */
/* Returns one of: "standalone", "merged", or NULL. Caller frees when non-NULL. */
char *cc_classify_summary_content_p(const json_t *content, int paraphrased) {
    char *text = cc_content_text_for_contains(content);
    if (!text) return NULL;
    char *rt = NULL;
    char *s = text;
    while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r' || *s == 11 || *s == 12) s++;
    char *delim = strstr(s, CC_MERGED_SUMMARY_DELIMITER);
    if (delim) {
        char *after = delim + strlen(CC_MERGED_SUMMARY_DELIMITER);
        while (*after == ' ' || *after == '\t' || *after == '\n' || *after == '\r' || *after == 11 || *after == 12) after++;
        rt = (cc_starts_with_summary_prefix(after) ||
              (paraphrased && cc_is_paraphrased_handoff_head(after)))
                 ? strdup("merged") : NULL;
    } else {
        rt = (cc_starts_with_summary_prefix(s) ||
              (paraphrased && cc_is_paraphrased_handoff_head(s)))
                 ? strdup("standalone") : NULL;
    }
    free(text);
    return rt;
}

char *cc_classify_summary_content(const json_t *content) {
    return cc_classify_summary_content_p(content, 0);
}

/* PoP: cc_is_context_summary_message @ agent/context_compressor.py:_is_context_summary_message */
int cc_is_context_summary_message(const json_t *message) {
    if (!message || message->type != JSON_OBJECT) return 0;
    if (cc_has_compressed_summary_metadata(message)) return 1;
    /* paraphrased arm only for finished assistant text rows */
    int paraphrased = 0;
    const json_t *role = json_obj_get(message, "role");
    if (role && role->type == JSON_STRING && strcmp(role->str_val, "assistant") == 0) {
        json_t *tcs = json_obj_get(message, "tool_calls");
        int tcs_truthy = 0;
        if (tcs) {
            switch (tcs->type) {
            case JSON_BOOL: tcs_truthy = tcs->bool_val; break;
            case JSON_NUMBER: tcs_truthy = tcs->num_val != 0.0; break;
            case JSON_STRING: tcs_truthy = tcs->str_val && tcs->str_val[0] != '\0'; break;
            case JSON_ARRAY: tcs_truthy = tcs->c.count > 0; break;
            case JSON_OBJECT: tcs_truthy = tcs->c.count > 0; break;
            default: tcs_truthy = 0; break;
            }
        }
        paraphrased = !tcs_truthy;
    }
    char *cls = cc_classify_summary_content_p(json_obj_get(message, "content"), paraphrased);
    int hit = cls != NULL;
    free(cls);
    return hit;
}

/* ── user-turn predicates ───────────────────────────────────────────────── */

/* PoP: cc_is_blank_user_turn @ agent/context_compressor.py:_is_blank_user_turn */
static int cc_all_ws(const char *s) {
    if (!s) return 1;
    for (const unsigned char *p = (const unsigned char *)s; *p; p++)
        if (!cc_is_ws(*p)) return 0;
    return 1;
}

int cc_is_blank_user_turn(const json_t *message) {
    if (!message || message->type != JSON_OBJECT) return 0;
    if (strcmp(json_get_str(message, "role", ""), "user") != 0) return 0;
    if (cc_is_context_summary_message(message)) return 0;
    json_t *content = json_obj_get(message, "content");
    if (!content || content->type == JSON_NULL) return 1;
    if (content->type == JSON_STRING) return cc_all_ws(content->str_val);
    if (content->type != JSON_ARRAY) return 0;
    int n = (int)json_len(content);
    for (int i = 0; i < n; i++) {
        json_t *part = json_get(content, (size_t)i);
        int blank_part = 0;
        if (part && part->type == JSON_STRING) {
            blank_part = cc_all_ws(part->str_val);
        } else if (part && part->type == JSON_OBJECT) {
            const char *t = json_get_str(part, "type", "");
            if (strcmp(t, "text") == 0 || strcmp(t, "input_text") == 0) {
                json_t *txt = json_obj_get(part, "text");
                blank_part = txt && txt->type == JSON_STRING &&
                             cc_all_ws(txt->str_val);
            }
        }
        if (!blank_part) return 0;
    }
    return 1;
}

static const char CC_SYNTH_CONTINUATION[] = "Continue from the compressed conversation context above. This marker exists because no human user turn was available.";
static const char CC_SYNTH_CONTINUATION_LEGACY[] = "Continue from the compressed conversation context above. This marker exists because the compacted transcript contained no preserved user turn.";
static const char CC_SYNTH_MAX_ITER[] = "You've reached the maximum number of tool-calling iterations allowed. Please provide a final response summarizing what you've found and accomplished so far, without calling any more tools.";
static const char CC_SYNTH_CODEX_INCOMPLETE[] = "[System: Your previous response contained only internal reasoning and never produced a visible answer or tool call. Do not keep thinking. Produce your final answer as plain text now (or make the tool call you were planning).]";
static const char CC_SYNTH_CODEX_ACK[] = "[System: Continue now. Execute the required tool calls and only send your final answer after completing the task.]";
static const char CC_SYNTH_DEGENERATE[] = "[System: Your previous message ended the turn with a fragment that is not a usable answer. If the task is unfinished, continue it and then give the complete answer. If that fragment WAS your complete answer, send it again exactly as before.]";
static const char CC_SYNTH_DROPPED_TOOLCALL[] = "Your previous turn indicated a tool call but none was included. Do not narrate a plan or restate intent \342\200\224 issue the actual tool call now to continue the task.";
static const char CC_SYNTH_EMPTY_TOOL[] = "You just executed tool calls but returned an empty response. Please process the tool results above and continue with the task.";
static const char CC_SYNTH_LEN_NETWORK_STUB[] = "[System: The previous response was cut off by a network error mid-stream \342\200\224 a transport interruption, NOT a change in your capabilities. Your tools are still fully available; call them as normal and ignore any earlier claim that you lack tool access. Continue the task from where you left off. Do not restart or repeat prior text.]";
static const char CC_SYNTH_LEN_NETWORK_STUB_LEGACY[] = "[System: The previous response was cut off by a network error mid-stream. Continue exactly where you left off. Do not restart or repeat prior text. Finish the answer directly.]";
static const char CC_SYNTH_LEN_OUTPUT_LIMIT[] = "[System: Your previous response was truncated by the output length limit. Continue exactly where you left off. Do not restart or repeat prior text. Finish the answer directly.]";
static const char CC_SYNTH_BG_PREFIX[] = "[IMPORTANT: Background process ";
static const char CC_SYNTH_DROPPED_TOOLS_PREFIX[] = "[System: Your previous tool call ";

/* PoP: cc_is_synthetic_compression_user_turn @ agent/context_compressor.py:_is_synthetic_compression_user_turn */
int cc_is_synthetic_compression_user_turn(const json_t *message) {
    if (!message || message->type != JSON_OBJECT) return 0;
    if (strcmp(json_get_str(message, "role", ""), "user") != 0) return 0;
    if (cc_is_context_summary_message(message)) return 1;
    json_t *content = json_obj_get(message, "content");
    char *text = cc_content_text_for_contains(content);
    int hit = 0;
    if (text) {
        char *stripped = cc_strip_dup(text);
        static const char *const EXACTS[] = {
            CC_SYNTH_CONTINUATION, CC_SYNTH_CONTINUATION_LEGACY,
            CC_SYNTH_MAX_ITER, CC_SYNTH_CODEX_INCOMPLETE,
            CC_SYNTH_CODEX_ACK, CC_SYNTH_DEGENERATE,
            CC_SYNTH_DROPPED_TOOLCALL, CC_SYNTH_EMPTY_TOOL,
            CC_SYNTH_LEN_NETWORK_STUB, CC_SYNTH_LEN_NETWORK_STUB_LEGACY,
            CC_SYNTH_LEN_OUTPUT_LIMIT, NULL,
        };
        for (int i = 0; EXACTS[i]; i++) {
            if (strcmp(stripped, EXACTS[i]) == 0) { hit = 1; break; }
        }
        if (!hit) {
            size_t tl = strlen(CC_TODO_INJECTION_HEADER);
            if (strncmp(stripped, CC_TODO_INJECTION_HEADER, tl) == 0 &&
                stripped[tl] == '\n')
                hit = 1;
            else if (strncmp(stripped, CC_SYNTH_BG_PREFIX,
                             strlen(CC_SYNTH_BG_PREFIX)) == 0)
                hit = 1;
            else if (strncmp(stripped, CC_SYNTH_DROPPED_TOOLS_PREFIX,
                             strlen(CC_SYNTH_DROPPED_TOOLS_PREFIX)) == 0)
                hit = 1;
        }
        free(stripped);
        free(text);
    }
    return hit;
}

/* PoP: cc_is_actionable_user_turn @ agent/context_compressor.py:_is_actionable_user_turn */
int cc_is_actionable_user_turn(const json_t *message) {
    if (!message || message->type != JSON_OBJECT) return 0;
    if (strcmp(json_get_str(message, "role", ""), "user") != 0) return 0;
    /* display_kind rows are scaffolding unless /steer (STEER_DISPLAY_KIND) */
    json_t *dk = json_obj_get(message, "display_kind");
    int dk_truthy = 0;
    if (dk) {
        switch (dk->type) {
        case JSON_BOOL: dk_truthy = dk->bool_val; break;
        case JSON_NUMBER: dk_truthy = dk->num_val != 0.0; break;
        case JSON_STRING: dk_truthy = dk->str_val && dk->str_val[0] != '\0'; break;
        case JSON_ARRAY: dk_truthy = dk->c.count > 0; break;
        case JSON_OBJECT: dk_truthy = dk->c.count > 0; break;
        default: dk_truthy = 0; break;
        }
    }
    int is_steer = dk && dk->type == JSON_STRING && dk->str_val &&
                   strcmp(dk->str_val, "steer") == 0;
    if ((dk_truthy && !is_steer) || cc_is_context_summary_message(message))
        return 0;
    return !cc_is_blank_user_turn(message);
}

/* PoP: cc_transcript_has_real_user_turn @ agent/context_compressor.py:_transcript_has_real_user_turn */
int cc_transcript_has_real_user_turn(const json_t *messages) {
    if (!messages || messages->type != JSON_ARRAY) return 0;
    int n = (int)json_len(messages);
    for (int i = 0; i < n; i++) {
        json_t *msg = json_get(messages, (size_t)i);
        if (!msg || msg->type != JSON_OBJECT) continue;
        if (strcmp(json_get_str(msg, "role", ""), "user") != 0) continue;
        if (cc_is_synthetic_compression_user_turn(msg)) continue;
        return 1;
    }
    return 0;
}

/* PoP: cc_is_real_user_turn @ session_rules.turns:_is_real_user_turn */
int cc_is_real_user_turn(const json_t *message) {
    return cc_is_actionable_user_turn(message) &&
           !cc_is_synthetic_compression_user_turn(message);
}

/* PoP: cc_find_last_user_message_idx @ agent/context_compressor.py:_find_last_user_message_idx */
long cc_pure_find_last_user_message_idx(const json_t *messages, long head_end) {
    if (!messages || messages->type != JSON_ARRAY) return -1;
    long n = (long)json_len(messages);
    for (long i = n - 1; i >= head_end && i >= 0; i--) {
        json_t *msg = json_get(messages, (size_t)i);
        if (msg && cc_is_real_user_turn(msg)) return i;
    }
    return -1;
}

/* PoP: cc_find_last_assistant_message_idx @ agent/context_compressor.py:_find_last_assistant_message_idx */
long cc_pure_find_last_assistant_message_idx(const json_t *messages, long head_end) {
    if (!messages || messages->type != JSON_ARRAY) return -1;
    long n = (long)json_len(messages);
    long last_any = -1;
    for (long i = n - 1; i >= head_end && i >= 0; i--) {
        json_t *msg = json_get(messages, (size_t)i);
        if (!msg || msg->type != JSON_OBJECT) continue;
        const json_t *role = json_obj_get(msg, "role");
        if (!role || role->type != JSON_STRING ||
            strcmp(role->str_val, "assistant") != 0)
            continue;
        if (cc_is_context_summary_message(msg)) continue;
        if (last_any < 0) last_any = i;
        json_t *content = json_obj_get(msg, "content");
        int text_bearing = 0;
        if (content && content->type == JSON_STRING) {
            text_bearing = !cc_all_ws(content->str_val);
        } else if (content && content->type == JSON_ARRAY) {
            for (size_t k = 0; k < content->c.count && !text_bearing; k++) {
                json_t *part = content->c.items[k];
                if (!part || part->type != JSON_OBJECT) continue;
                json_t *t = json_obj_get(part, "text");
                if (!t || t->type != JSON_STRING || !t->str_val || !t->str_val[0])
                    t = json_obj_get(part, "content");
                if (t && t->type == JSON_STRING && !cc_all_ws(t->str_val))
                    text_bearing = 1;
            }
        }
        if (text_bearing) return i;
    }
    return last_any;
}

extern long cc_micro_find_turn_pair_end(json_t *messages, long user_idx);

/* PoP: cc_ensure_last_user_message_in_tail @ agent/context_compressor.py:_ensure_last_user_message_in_tail */
long cc_ensure_last_user_message_in_tail__alt(const json_t *messages, long cut_idx,
                                         long head_end) {
    long last_user_idx = cc_pure_find_last_user_message_idx(messages, head_end);
    if (last_user_idx < 0 || last_user_idx >= cut_idx) return cut_idx;
    long adjusted = last_user_idx > head_end + 1 ? last_user_idx : head_end + 1;
    if (adjusted > last_user_idx) {
        long pair_end = cc_micro_find_turn_pair_end((json_t *)messages, last_user_idx);
        return pair_end > head_end + 1 ? pair_end : head_end + 1;
    }
    return adjusted;
}



/* PoP: cc_snapshot_preflight_display_tokens @ agent/context_compressor.py:snapshot_preflight_display_tokens */
long cc_snapshot_preflight_display_tokens(const json_t *state) {
    if (!state || state->type != JSON_OBJECT) return 0;
    const json_t *v = json_obj_get(state, "last_prompt_tokens");
    return (v && v->type == JSON_NUMBER) ? (long)v->num_val : 0;
}

/* PoP: cc_rollback_interrupted_preflight_display_tokens @ agent/context_compressor.py:rollback_interrupted_preflight_display_tokens */
void cc_rollback_interrupted_preflight_display_tokens(json_t *state, long snapshot) {
    if (!state || state->type != JSON_OBJECT) return;
    extern void cc_state_set_num(json_t *state, const char *key, double val);
    const json_t *aw = json_obj_get(state, "awaiting_real_usage_after_compression");
    int awaiting = 0;
    if (aw) {
        switch (aw->type) {
        case JSON_BOOL: awaiting = aw->bool_val; break;
        case JSON_NUMBER: awaiting = aw->num_val != 0.0; break;
        case JSON_STRING: awaiting = aw->str_val && aw->str_val[0] != '\0'; break;
        default: awaiting = 0; break;
        }
    }
    if (awaiting && cc_snapshot_preflight_display_tokens(state) == -1) return;
    cc_state_set_num(state, "last_prompt_tokens", (double)snapshot);
}

/* PoP: cc_maybe_seed_preflight_display_tokens @ agent/context_compressor.py:maybe_seed_preflight_display_tokens */
void cc_maybe_seed_preflight_display_tokens(json_t *state, long preflight_tokens) {
    if (!state || state->type != JSON_OBJECT) return;
    extern void cc_state_set_num(json_t *state, const char *key, double val);
    if (cc_snapshot_preflight_display_tokens(state) == 0 && preflight_tokens > 0)
        cc_state_set_num(state, "last_prompt_tokens", (double)preflight_tokens);
}


/* PoP: cc_init_compressor_state @ agent/context_compressor.py:__init__ */
/* Constructor state construction on a json_t state object from an
 * args object. Provider-scoped threshold keys are NOT ranked here
 * (bare longest-substring keys only, via cc_resolve_model_threshold);
 * the session-compaction reset delegates to the flow port. */
extern void cc_flow_reset_session_compaction_state(void *io, json_t *state);

static const char *cc_init_str(const json_t *args, const char *key) {
    const json_t *v = args ? json_obj_get(args, key) : NULL;
    return (v && v->type == JSON_STRING && v->str_val) ? v->str_val : "";
}

static double cc_init_num(const json_t *args, const char *key, double def) {
    const json_t *v = args ? json_obj_get(args, key) : NULL;
    return (v && v->type == JSON_NUMBER) ? v->num_val : def;
}

static int cc_init_int_or(const json_t *args, const char *key, long dflt) {
    const json_t *v = args ? json_obj_get(args, key) : NULL;
    if (!v || v->type == JSON_NULL) return (int)dflt;
    if (v->type == JSON_BOOL) return v->bool_val ? (int)dflt : 0;
    if (v->type == JSON_NUMBER) {
        if (v->num_val == 0.0) return (int)dflt;
        return (int)v->num_val;
    }
    if (v->type == JSON_STRING) {
        long c = cc_coerce_threshold_tokens_cap(v);
        return c > 0 ? (int)c : (int)dflt;
    }
    return (int)dflt;
}

void cc_init_compressor_state(json_t *state, const json_t *args) {
    if (!state || state->type != JSON_OBJECT) return;
    extern void cc_state_set_num(json_t *state, const char *key, double val);
    extern void cc_state_set_null(json_t *state, const char *key);
    const char *model = cc_init_str(args, "model");
    json_set(state, "model", json_string(model));
    json_set(state, "base_url", json_string(cc_init_str(args, "base_url")));
    json_set(state, "api_key", json_string(cc_init_str(args, "api_key")));
    json_set(state, "provider", json_string(cc_init_str(args, "provider")));
    json_set(state, "api_mode", json_string(cc_init_str(args, "api_mode")));
    const char *tm = cc_init_str(args, "tail_mode");
    json_set(state, "tail_mode",
             json_string(strcmp(tm, "legacy") == 0 ? "legacy" : "lean"));
    const json_t *cp = args ? json_obj_get(args, "custom_providers") : NULL;
    json_set(state, "custom_providers",
             (cp && cp->type != JSON_NULL) ? json_copy(cp) : json_null());
    const json_t *mt = args ? json_obj_get(args, "model_thresholds") : NULL;
    json_t *mt_copy = (mt && mt->type == JSON_OBJECT) ? json_copy(mt) : json_object();
    json_set(state, "model_thresholds", mt_copy);
    double threshold_percent = cc_init_num(args, "threshold_percent", 0.5);
    cc_state_set_num(state, "_config_threshold_percent", threshold_percent);
    double base_threshold = threshold_percent;
    if (mt_copy->c.count > 0 && model[0]) {
        const char **keys = malloc(sizeof(char *) * mt_copy->c.count);
        double *vals = malloc(sizeof(double) * mt_copy->c.count);
        if (keys && vals) {
            for (size_t i = 0; i < mt_copy->c.count; i++) {
                keys[i] = mt_copy->c.keys[i];
                json_t *vv = mt_copy->c.items[i];
                vals[i] = (vv && vv->type == JSON_NUMBER) ? vv->num_val : 0.0;
            }
            base_threshold = cc_resolve_model_threshold(
                model, (const char *const *)keys, vals,
                (int)mt_copy->c.count, threshold_percent);
        }
        free(keys);
        free(vals);
    }
    cc_state_set_num(state, "_base_threshold_percent", base_threshold);
    cc_state_set_num(state, "threshold_percent", base_threshold);
    {
        const json_t *capv = args ? json_obj_get(args, "threshold_tokens_cap") : NULL;
        long cap = cc_coerce_threshold_tokens_cap(capv);
        if (cap > 0) cc_state_set_num(state, "threshold_tokens_cap", (double)cap);
        else cc_state_set_null(state, "threshold_tokens_cap");
    }
    cc_state_set_null(state, "_aux_context_ceiling");
    cc_state_set_num(state, "protect_first_n",
                     (double)cc_init_int_or(args, "protect_first_n", 3));
    cc_state_set_num(state, "protect_last_n",
                     (double)cc_init_int_or(args, "protect_last_n", 20));
    cc_state_set_num(state, "proactive_prune_tokens",
                     (double)cc_init_int_or(args, "proactive_prune_tokens", 0));
    {
        long v = cc_init_int_or(args, "proactive_prune_min_result_chars", 8000);
        cc_state_set_num(state, "proactive_prune_min_result_chars",
                         (double)(v > 200 ? v : 200));
    }
    {
        /* Python: max(0, int(proactive_prune_min_reclaim_tokens or 0)) with
         * parameter default 4096 (explicit 0 stays 0). */
        const json_t *rv = args ? json_obj_get(args, "proactive_prune_min_reclaim_tokens") : NULL;
        long v;
        if (!rv) v = 4096;
        else if (rv->type == JSON_NUMBER) v = (long)rv->num_val;
        else if (rv->type == JSON_STRING) {
            long c = cc_coerce_threshold_tokens_cap(rv);
            v = c > 0 ? c : 0;
        } else v = 0;
        cc_state_set_num(state, "proactive_prune_min_reclaim_tokens",
                         (double)(v > 0 ? v : 0));
    }
    cc_state_set_num(state, "_proactive_prune_rearm_tokens", 0.0);
    cc_state_set_num(state, "_proactive_prune_cold_credit", 0.0);
    cc_state_set_null(state, "_last_reclaim_block_warn");
    cc_state_set_num(state, "min_tail_user_messages",
                     (double)cc_init_int_or(args, "min_tail_user_messages", 1));
    {
        double r = cc_init_num(args, "summary_target_ratio", 0.20);
        if (r < 0.10) r = 0.10;
        if (r > 0.80) r = 0.80;
        cc_state_set_num(state, "summary_target_ratio", r);
    }
    const json_t *qv = args ? json_obj_get(args, "quiet_mode") : NULL;
    int quiet = (qv && qv->type == JSON_BOOL && qv->bool_val) ? 1 : 0;
    json_set(state, "quiet_mode", json_bool(quiet ? true : false));
    {
        const json_t *mv = args ? json_obj_get(args, "max_tokens") : NULL;
        long mtok = cc_coerce_threshold_tokens_cap(mv);
        if (mtok > 0) cc_state_set_num(state, "max_tokens", (double)mtok);
        else cc_state_set_null(state, "max_tokens");
    }
    const json_t *av = args ? json_obj_get(args, "abort_on_summary_failure") : NULL;
    json_set(state, "abort_on_summary_failure",
             json_bool(av && av->type == JSON_BOOL && av->bool_val));
    json_set(state, "_micro_compact_enabled", json_bool(false));
    cc_state_set_num(state, "_micro_compact_cursor", 0.0);
    json_set(state, "_micro_compact_rolling_summary", json_string(""));
    cc_state_set_num(state, "_micro_compact_consecutive_failures", 0.0);
    cc_state_set_num(state, "_micro_compact_last_failure_cursor", -1.0);
    cc_state_set_num(state, "_micro_compact_defrag_threshold_tokens", 2000.0);
    json_set(state, "_flush_scan_cursor_invalidated", json_bool(false));
    cc_state_set_num(state, "_micro_compact_passes", 0.0);
    cc_state_set_num(state, "_micro_compact_tokens_saved_total", 0.0);
    cc_state_set_num(state, "_micro_compact_turns_since_pass", 0.0);
    cc_state_set_num(state, "_micro_compact_every_n_turns", 1.0);
    const json_t *ccl = args ? json_obj_get(args, "config_context_length") : NULL;
    json_set(state, "_config_context_length",
             (ccl && ccl->type == JSON_NUMBER) ? json_copy(ccl) : json_null());
    cc_state_set_num(state, "_configured_threshold_percent", base_threshold);
    cc_state_set_null(state, "_resolved_context_length");
    cc_state_set_null(state, "_threshold_tokens");
    cc_state_set_null(state, "_tail_token_budget");
    cc_state_set_null(state, "_max_summary_tokens");
    cc_state_set_num(state, "compression_count", 0.0);
    json_set(state, "_log_init_summary", json_bool(quiet ? false : true));
    json_set(state, "_context_probed", json_bool(false));
    cc_state_set_num(state, "last_prompt_tokens", 0.0);
    cc_state_set_num(state, "last_completion_tokens", 0.0);
    cc_state_set_num(state, "last_real_prompt_tokens", 0.0);
    cc_state_set_num(state, "last_compression_rough_tokens", 0.0);
    json_set(state, "awaiting_real_usage_after_compression", json_bool(false));
    json_set(state, "_provider_omits_usage", json_bool(false));
    json_set(state, "summary_model",
             json_string(cc_init_str(args, "summary_model_override")));
    cc_state_set_null(state, "_session_db");
    cc_state_set_null(state, "_persistence");
    json_set(state, "_session_id", json_string(""));
    cc_flow_reset_session_compaction_state(NULL, state);
    json_set(state, "_last_summary_auth_failure", json_bool(false));
    json_set(state, "_last_summary_network_failure", json_bool(false));
    json_set(state, "_last_summary_truncated_failure", json_bool(false));
    json_set(state, "_last_summary_empty_content_failure", json_bool(false));
    json_set(state, "_last_summary_overload_failure", json_bool(false));
}


/* PoP: cc_ground_historical_task_snapshot @ agent/context_compressor.py:_ground_historical_task_snapshot */
/* Section spans use the same _HISTORICAL_TASK_SECTION_RE semantics as
 * cc_validate_summary_user_provenance: header at line start, whitespace
 * run containing a newline, lazy body to next "^## " line or EOS.
 * Returns a NEW string. Caller frees. */
static const char *cc_section_span(const char *text, const char *from,
                                   const char **end_out) {
    static const char *const HEADS[2] = {"## Historical Task Snapshot",
                                         "## Active Task"};
    for (const char *p = from; *p; p++) {
        if (p != text && p[-1] != '\n') continue;
        for (int h = 0; h < 2; h++) {
            size_t hl = strlen(HEADS[h]);
            if (strncmp(p, HEADS[h], hl) != 0) continue;
            const char *q = p + hl;
            int saw_nl = 0;
            while (*q && cc_is_ws((unsigned char)*q)) {
                if (*q == '\n') saw_nl = 1;
                q++;
            }
            if (!saw_nl) continue;
            const char *end = q;
            while (*end) {
                const char *nl = strchr(end, '\n');
                if (!nl) { end += strlen(end); break; }
                if (strncmp(nl + 1, "## ", 3) == 0) { end = nl + 1; break; }
                end = nl + 1;
            }
            *end_out = end;
            return p;
        }
    }
    return NULL;
}

char *cc_ground_historical_task_snapshot(const char *summary,
                                         const json_t *messages) {
    if (!summary) summary = "";
    char *snapshot = cc_latest_user_task_snapshot(messages);
    if (!snapshot) return strdup(summary);
    char *body = cc_strip_summary_prefix(summary);
    static const char HEADING[] = "## Historical Task Snapshot";
    size_t rlen = strlen(HEADING) + 1 + strlen(snapshot) + 2;
    char *replacement = malloc(rlen + 1);
    if (!replacement) { free(snapshot); free(body); return strdup(summary); }
    snprintf(replacement, rlen + 1, "%s\n%s\n\n", HEADING, snapshot);
    free(snapshot);
    const char *end = NULL;
    const char *first = cc_section_span(body, body, &end);
    char *result;
    if (!first) {
        size_t need = strlen(replacement) + strlen(body) + 1;
        result = malloc(need);
        if (result) snprintf(result, need, "%s%s", replacement, body);
    } else {
        /* replace first section with replacement, drop later ones */
        size_t cap = strlen(body) + strlen(replacement) + 1;
        result = malloc(cap);
        if (result) {
            size_t off = 0;
            const char *cursor = body;
            int seen = 0;
            result[0] = '\0';
            for (;;) {
                const char *mstart = cc_section_span(body, cursor, &end);
                if (!mstart) {
                    size_t tail = strlen(cursor);
                    memcpy(result + off, cursor, tail);
                    off += tail;
                    result[off] = '\0';
                    break;
                }
                size_t pre = (size_t)(mstart - cursor);
                memcpy(result + off, cursor, pre);
                off += pre;
                if (!seen) {
                    size_t rl = strlen(replacement);
                    memcpy(result + off, replacement, rl);
                    off += rl;
                    seen = 1;
                }
                result[off] = '\0';
                cursor = end;
                if (!*cursor) break;
            }
        }
    }
    free(replacement);
    free(body);
    if (!result) return strdup(summary);
    char *stripped = cc_strip_dup(result);
    free(result);
    return stripped;
}

/* PoP: cc_ensure_last_n_user_messages_in_tail @ agent/context_compressor.py:_ensure_last_n_user_messages_in_tail */
long cc_ensure_last_n_user_messages_in_tail(const json_t *messages, long cut_idx,
                                            long head_end, long n) {
    if (n <= 1) return cc_ensure_last_user_message_in_tail__alt(messages, cut_idx, head_end);
    if (!messages || messages->type != JSON_ARRAY) return cut_idx;
    long total = (long)json_len(messages);
    long *indices = malloc(sizeof(long) * (size_t)(total > 0 ? total : 1));
    if (!indices) return cut_idx;
    long count = 0;
    for (long i = total - 1; i >= head_end && i >= 0; i--) {
        json_t *msg = json_get(messages, (size_t)i);
        if (msg && cc_is_real_user_turn(msg)) indices[count++] = i;
    }
    long result;
    if (count == 0) {
        result = cut_idx;
    } else {
        long pick = indices[n < count ? n - 1 : count - 1];
        if (pick >= cut_idx) result = cut_idx;
        else result = pick > head_end + 1 ? pick : head_end + 1;
    }
    free(indices);
    return result;
}

/* PoP: cc_blank_echo_indices_after @ agent/context_compressor.py:_blank_echo_indices_after */
/* Returns a malloc'd int array of removable indices; *out_count set. Caller frees.
 * Returns NULL when no removable run. */
int *cc_blank_echo_indices_after(const json_t *messages, int user_idx, int *out_count) {
    static int empty[0];  /* not used; we always malloc */
    (void)empty;
    int *result = NULL;
    *out_count = 0;
    if (!messages || messages->type != JSON_ARRAY) return NULL;
    int n = (int)json_len(messages);
    if (user_idx < 0) return NULL;
    int idx = user_idx + 1;
    int cap = 0;
    while (idx < n && cc_is_blank_user_turn(json_get(messages, (size_t)idx))) {
        if (*out_count >= cap) { cap = cap ? cap*2 : 4; int *r2 = realloc(result, cap*sizeof(int)); if(!r2){free(result);*out_count=0;return NULL;} result = r2; }
        result[(*out_count)++] = idx;
        idx++;
    }
    if (*out_count == 0 || idx >= n) { free(result); *out_count = 0; return NULL; }
    if (strcmp(json_get_str(json_get(messages, (size_t)idx), "role", ""), "assistant") != 0) {
        free(result); *out_count = 0; return NULL;
    }
    return result;
}

/* ── summary discovery / unwrap ─────────────────────────────────────────── */

/* PoP: cc_strip_archive_list @ tools/results.py:strip_archive_list */
/* Removes generated archive-list blocks:
 * \n*<HEADING>(?:\n- [^\n]*cache/pruned/<name>)+(?=\n|$)
 * then rstrips. No heading present -> unchanged copy. */
char *cc_strip_archive_list(const char *summary) {
    if (!summary) return strdup("");
    static const char HEADING[] =
        "Archived tool output (exact originals; read_file a path to recover one):";
    if (!strstr(summary, HEADING)) return strdup(summary);
    char *text = strdup(summary);
    if (!text) return NULL;
    for (;;) {
        char *hit = strstr(text, HEADING);
        if (!hit) break;
        /* block must have >=1 "- ...cache/pruned/<name>" line */
        const char *p = hit + strlen(HEADING);
        int items = 0;
        const char *block_end = NULL;
        while (p[0] == '\n' && p[1] == '-') {
            const char *eol = strchr(p + 1, '\n');
            size_t linelen = eol ? (size_t)(eol - p) : strlen(p);
            /* line must contain "cache/pruned/" + [A-Za-z0-9_.-]+ */
            const char *seg = NULL;
            for (size_t i = 0; i + 13 <= linelen; i++) {
                if (strncmp(p + i, "cache/pruned/", 13) == 0) { seg = p + i + 13; break; }
            }
            if (!seg) break;
            const char *q = seg;
            while (*q && ((*q >= 'A' && *q <= 'Z') || (*q >= 'a' && *q <= 'z') ||
                          (*q >= '0' && *q <= '9') || *q == '_' || *q == '.' || *q == '-'))
                q++;
            if (q == seg) break;
            items++;
            block_end = eol ? eol : p + linelen;
            if (!eol) break;
            p = eol;
        }
        if (!items) break;
        /* removal span: preceding newlines (\n*) through block_end */
        char *start = hit;
        while (start > text && start[-1] == '\n') start--;
        size_t tail_len = strlen(block_end);
        memmove(start, block_end, tail_len + 1);
        /* continue scanning from removal point (recompute) */
    }
    /* rstrip */
    size_t L = strlen(text);
    while (L > 0 && cc_is_ws((unsigned char)text[L - 1])) text[--L] = '\0';
    return text;
}

/* PoP: cc_find_context_summaries @ agent/context_compressor.py:_find_context_summaries */
/* Fills out_idx[] (caller-sized >= end-start) and out_bodies[] (caller frees each).
 * Returns count of summaries found. */
int cc_find_context_summaries(const json_t *messages, int start, int end,
                              int *out_idx, char **out_bodies, int limit) {
    if (!messages || messages->type != JSON_ARRAY) return 0;
    int n = (int)json_len(messages);
    int count = 0;
    for (int idx = start; idx < end && idx < n && count < limit; idx++) {
        json_t *msg = json_get(messages, (size_t)idx);
        if (!cc_is_context_summary_message(msg)) continue;
        char *stripped = cc_strip_summary_prefix(cc_content_text_for_contains(json_obj_get(msg, "content")));
        char *body = cc_strip_archive_list(stripped);
        free(stripped);
        out_idx[count] = idx;
        out_bodies[count] = body;
        count++;
    }
    return count;
}

bool cc_is_compaction_summary_message(const json_t *message);   /* defined below; the strip needs it here */

/* PoP: json_t @ agent/context_compressor.py:_strip_context_summary_handoff_message */
/* Returns a NEW message json_t (caller frees) with stale handoff data dropped, merged prior-tail content
 * preserved -- and NULL for a STANDALONE handoff, which is the contract the reference states outright:
 *   "Returns a copy for non-handoff rows, the unwrapped prior-tail content for merged handoffs
 *    (delimiter form, or legacy end-marker form), and None for standalone ones."   (session_rules/turns.py:641-644)
 * The port used to return a copy in every case, which made every caller's `is not None` test vacuously true -- in
 * particular _handoff_carries_live_user_content, so reference_handoff_would_drive_next_model_call could never be true
 * (a summary-only turn was never recognised). The watercup gate for this function documented the gap and excluded
 * those cases from its walk; this closes it. */
json_t *cc_strip_context_summary_handoff_message(const json_t *message) {
    if (!message || message->type != JSON_OBJECT) return json_copy(message);   /* not a dict: returned as-is */
    json_t *content = json_obj_get(message, "content");
    if (!cc_is_compaction_summary_message(message)) return json_copy(message); /* non-handoff row: a copy */

    if (content && content->type == JSON_STRING) {
        const char *c = content->str_val ? content->str_val : "";
        char *prior = NULL;
        if (strstr(c, CC_MERGED_SUMMARY_DELIMITER)) {
            prior = strdup(c);
            if (!prior) return NULL;
            char *d = strstr(prior, CC_MERGED_SUMMARY_DELIMITER);
            *d = '\0';
            /* content.split(delim, 1)[0].strip() -- BOTH ends */
            size_t pl = strlen(prior);
            while (pl && (prior[pl - 1] == ' ' || prior[pl - 1] == '\t' || prior[pl - 1] == '\n' || prior[pl - 1] == '\r'))
                prior[--pl] = '\0';
            char *p = prior;
            while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
            if (strncmp(p, CC_MERGED_PRIOR_CONTEXT_HEADER, strlen(CC_MERGED_PRIOR_CONTEXT_HEADER)) == 0) {
                p += strlen(CC_MERGED_PRIOR_CONTEXT_HEADER);
                while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
            }
            if (!*p) { free(prior); prior = NULL; }
            else if (p != prior) memmove(prior, p, strlen(p) + 1);
        } else {
            char *mc = strstr(c, CC_SUMMARY_END_MARKER);
            if (mc) {
                prior = strdup(mc + strlen(CC_SUMMARY_END_MARKER));
                if (!prior) return NULL;
                char *r = prior;
                while (*r == ' ' || *r == '\t' || *r == '\n' || *r == '\r') r++;
                if (!*r) { free(prior); prior = NULL; }
                else if (r != prior) memmove(prior, r, strlen(r) + 1);
            }
        }
        if (prior) {
            json_t *out = json_copy(message);
            json_set(out, "content", json_string(prior));
            json_obj_del(out, CC_COMPRESSED_SUMMARY_METADATA_KEY);
            free(prior);
            return out;
        }
        return NULL;                                            /* standalone: nothing to keep */
    }

    if (content && content->type == JSON_ARRAY) {
        /* List content: keep the parts before the delimiter (the reference unwraps block lists the same way). */
        json_t *kept = json_array();
        int found = 0;
        size_t n = json_len(content);
        for (size_t i = 0; i < n; i++) {
            json_t *part = json_get(content, i);
            const char *txt = NULL;
            if (part && part->type == JSON_OBJECT) txt = json_get_str(part, "text", NULL);
            else if (part && part->type == JSON_STRING) txt = part->str_val;
            if (txt && strstr(txt, CC_MERGED_SUMMARY_DELIMITER)) { found = 1; break; }
            json_append(kept, json_copy(part));
        }
        if (found && json_len(kept) > 0) {
            json_t *out = json_copy(message);
            json_set(out, "content", kept);
            json_obj_del(out, CC_COMPRESSED_SUMMARY_METADATA_KEY);
            return out;
        }
        json_free(kept);
        return NULL;
    }
    return NULL;                                                /* summary with no string/list body: standalone */
}

/* ── threshold math (pure) ──────────────────────────────────────────────── */

/* PoP: cc_coerce_threshold_tokens_cap @ agent/context_compressor.py:_coerce_threshold_tokens_cap */
long cc_coerce_threshold_tokens_cap(const json_t *value) {
    if (!value || value->type == JSON_NULL) return -1; /* None */
    long iv;
    if (value->type == JSON_NUMBER) iv = (long)value->num_val;
    else if (value->type == JSON_STRING) {
        char *endp = NULL;
        iv = strtol(value->str_val, &endp, 10);
        if (endp == value->str_val || *endp != '\0') return -1;
    } else return -1;
    return iv > 0 ? iv : -1;
}

/* PoP: cc_effective_threshold_percent @ agent/context_compressor.py:_effective_threshold_percent */
double cc_effective_threshold_percent(long context_length, double threshold_percent) {
    if (context_length > 0 && context_length < CC_SMALL_CTX_WINDOW_LIMIT)
        return (threshold_percent > CC_SMALL_CTX_THRESHOLD_PERCENT)
                   ? threshold_percent : CC_SMALL_CTX_THRESHOLD_PERCENT;
    return threshold_percent;
}

/* PoP: cc_compute_threshold_tokens @ agent/context_compressor.py:_compute_threshold_tokens */
long cc_compute_threshold_tokens(long context_length, double threshold_percent,
                                  long max_tokens) {
    long effective_window = context_length - (max_tokens > 0 ? max_tokens : 0);
    if (effective_window <= 0) effective_window = context_length;
    long pct_value = (long)(effective_window * threshold_percent);
    long floored = pct_value > CC_MINIMUM_CONTEXT_LENGTH ? pct_value : CC_MINIMUM_CONTEXT_LENGTH;
    /* MISSING RULE, added after measuring against live Python: the floor must not consume output headroom.
     * Python: trigger_cap = int(effective_window * 0.85);
     *         if effective_window > 0 and floored > pct_value and floored > trigger_cap:
     *             floored = max(pct_value, trigger_cap)
     * Without it, a near-minimum window whose floor binds returns the floor and triggers at ~98% of the
     * budget instead of 85% -- the case the rule was introduced for (#14690), where providers that clip
     * over-window prompts never raise the overflow backstop and the session wedges. */
    long trigger_cap = (long)(effective_window * CC_MIN_CTX_TRIGGER_RATIO);
    if (effective_window > 0 && floored > pct_value && floored > trigger_cap) {
        floored = pct_value > trigger_cap ? pct_value : trigger_cap;
    }
    if (effective_window > 0 && floored >= effective_window) {
        long r = (long)(effective_window * CC_MIN_CTX_TRIGGER_RATIO);
        if (r > effective_window - 1) r = effective_window - 1;
        if (r < 1) r = 1;
        return r;
    }
    return floored;
}

/* PoP: cc_apply_threshold_tokens_cap @ agent/context_compressor.py:_apply_threshold_tokens_cap */
/* Pure: returns the clamped threshold_tokens given cap + context_length. */
long cc_apply_threshold_tokens_cap(long threshold_tokens, long threshold_tokens_cap,
                                    long context_length) {
    if (threshold_tokens_cap > 0) {
        long effective_cap = (threshold_tokens_cap < context_length)
                                 ? threshold_tokens_cap : context_length;
        if (effective_cap < threshold_tokens) return effective_cap;
    }
    return threshold_tokens;
}

/* ── restart-handoff probe bounds (pure) ────────────────────────────────── */

/* PoP: cc_restart_handoff_probe_bounds @ agent/context_compressor.py:_restart_handoff_probe_bounds */
void cc_restart_handoff_probe_bounds(const json_t *messages, int protect_first_n,
                                     int *out_start, int *out_end) {
    *out_start = 0; *out_end = 0;
    if (!messages || messages->type != JSON_ARRAY || protect_first_n <= 0) return;
    int n = (int)json_len(messages);
    int first_non_system = (n > 0 && strcmp(json_get_str(json_get(messages,0),"role",""),"system")==0) ? 1 : 0;
    int end = first_non_system + protect_first_n + CC_RESTART_HANDOFF_PROBE_EXTRA_MESSAGES;
    if (end > n) end = n;
    *out_start = first_non_system;
    *out_end = end;
}

/* PoP: cc_effective_protect_first_n @ agent/context_compressor.py:_effective_protect_first_n */
int cc_effective_protect_first_n(int compression_count, int has_previous_summary,
                                 int protect_first_n) {
    if (compression_count >= 1 || has_previous_summary) return 0;
    return protect_first_n > 0 ? protect_first_n : 0;
}

/* ── template_visible_role ───────────────────────────────────────────── */

static char *cc_str_strip(char *s) {
    if (!s) return NULL;
    char *start = s;
    while (*start && isspace((unsigned char)*start)) start++;
    if (*start == '\0') { s[0] = '\0'; return s; }
    char *end = start + strlen(start) - 1;
    while (end > start && isspace((unsigned char)*end)) { *end = '\0'; end--; }
    if (start != s) memmove(s, start, strlen(start) + 1);
    return s;
}

static const char *cc_rfind_substr(const char *hay, const char *needle) {
    if (!hay || !needle || !*needle) return NULL;
    size_t hlen = strlen(hay), nlen = strlen(needle);
    if (nlen > hlen) return NULL;
    const char *r = NULL;
    for (const char *p = hay; *p; p++) {
        if (strncmp(p, needle, nlen) == 0) r = p;
    }
    return r;
}

static int cc_str_is_blank(const char *s) {
    if (!s) return 1;
    for (const char *p = s; *p; p++) if (!isspace((unsigned char)*p)) return 0;
    return 1;
}

/* PoP: skips @ agent/context_compressor.py:_template_visible_role */
const char *template_visible_role(const json_t *message) {
    if (!message || message->type != JSON_OBJECT) return NULL;
    const char *role = json_get_str(message, "role", NULL);
    if (!role) return NULL;
    if (strcmp(role, "tool") == 0) return NULL;
    if (strcmp(role, "assistant") == 0) {
        json_t *tc = json_obj_get(message, "tool_calls");
        if (tc) return NULL;
    }
    return role;
}

/* ── reasoning_details_text_chars ────────────────────────────────────── */

/* PoP: cc_reasoning_details_text_chars @ agent/context_compressor.py:_reasoning_details_text_chars */
long reasoning_details_text_chars(const json_t *value) {
    if (!value) return 0;
    if (value->type == JSON_STRING) return (long)strlen(value->str_val);
    long total = 0;
    /* Python: isinstance(value, dict) -> [value]; list/tuple/set -> iterate.
     * A bare dict is treated as a single part. */
    if (value->type == JSON_OBJECT) {
        const char *text = NULL;
        json_t *t = json_obj_get(value, "thinking");
        if (t && t->type == JSON_STRING) text = t->str_val;
        if (!text) { t = json_obj_get(value, "text"); if (t && t->type == JSON_STRING) text = t->str_val; }
        if (!text) { t = json_obj_get(value, "summary"); if (t && t->type == JSON_STRING) text = t->str_val; }
        if (text) total += (long)strlen(text);
    } else if (value->type == JSON_ARRAY) {
        for (size_t i = 0; i < value->c.count; i++) {
            json_t *part = json_get(value, i);
            if (!part) continue;
            if (part->type == JSON_STRING) {
                total += (long)strlen(part->str_val);
            } else if (part->type == JSON_OBJECT) {
                const char *text = NULL;
                json_t *t = json_obj_get(part, "thinking");
                if (t && t->type == JSON_STRING) text = t->str_val;
                if (!text) { t = json_obj_get(part, "text"); if (t && t->type == JSON_STRING) text = t->str_val; }
                if (!text) { t = json_obj_get(part, "summary"); if (t && t->type == JSON_STRING) text = t->str_val; }
                if (text) total += (long)strlen(text);
            }
        }
    }
    return total;
}

/* ── rolling_summary_from_marker ─────────────────────────────────────── */

/* PoP: cc_rolling_summary_from_marker @ agent/micro_compaction.py:_rolling_summary_from_marker */
char *rolling_summary_from_marker(const char *content) {
    /* Python: if not isinstance(content, str) or not content.strip(): return "" */
    if (!content || cc_str_is_blank(content)) return strdup("");
    const char *body = content;
    const char *idx = cc_rfind_substr(body, CC_HISTORICAL_TASK_HEADING);
    if (idx) body = idx + strlen(CC_HISTORICAL_TASK_HEADING);
    const char *end = strstr(body, CC_SUMMARY_END_MARKER);
    char *r;
    if (end) {
        size_t blen = (size_t)(end - body);
        r = (char *)malloc(blen + 1);
        if (!r) return NULL;
        memcpy(r, body, blen); r[blen] = '\0';
    } else {
        r = strdup(body);
    }
    if (!r) return NULL;
    return cc_str_strip(r);
}

/* ── render_micro_marker_content ─────────────────────────────────────── */

/* PoP: cc_render_micro_marker_content @ agent/micro_compaction.py:_render_micro_marker_content */
char *render_micro_marker_content(const char *summary_text) {
    char *stripped = cc_str_strip(strdup(summary_text ? summary_text : ""));
    if (!stripped) stripped = strdup("");
    if(!stripped) return NULL;
    size_t len = strlen(CC_SUMMARY_PREFIX) + 2 + strlen(CC_HISTORICAL_TASK_HEADING) + 1
                 + strlen(stripped) + 2 + 1 + strlen(CC_SUMMARY_END_MARKER) + 1;
    char *r = (char *)malloc(len);
    if (!r) { free(stripped); return NULL; }
    snprintf(r, len, "%s\n\n%s\n%s\n\n%s",
             CC_SUMMARY_PREFIX, CC_HISTORICAL_TASK_HEADING, stripped,
             CC_SUMMARY_END_MARKER);
    free(stripped);
    return r;
}

/* ── merge_adjacent_user_turns ────────────────────────────────────────── */

/* PoP: messages @ agent/micro_compaction.py:_merge_adjacent_user_turns */
/* Faithful port: builds a new list merging consecutive plain-text user turns */
/* (\n\n-joined), skipping tool/summary messages. Drops the api_content sidecar */
/* on merged messages (drop_stale_api_content). Returns the new count. The */
/* caller frees the returned array via json_free. */
int merge_adjacent_user_turns(json_t *result, json_t **out_merged) {
    *out_merged = json_array();
    if (!result || result->type != JSON_ARRAY) return 0;
    json_t *merged = *out_merged;
    long prev_content_len = 0;
    const char *prev_content = NULL;
    int prev_mergeable = 0;
    for (size_t i = 0; i < result->c.count; i++) {
        json_t *msg = json_get(result, i);
        if (!msg || msg->type != JSON_OBJECT) continue;
        const char *role = json_get_str(msg, "role", "");
        int is_user = (strcmp(role, "user") == 0);
        int is_summary = json_obj_get(msg, CC_COMPRESSED_SUMMARY_METADATA_KEY) != NULL;
        json_t *mc = json_obj_get(msg, "content");
        int is_plain_text = mc && mc->type == JSON_STRING;
        /* Python merge condition: both user, no summary metadata, both content
         * are str. prev_content_len tracks the prev's content string (may be
         * empty but non-NULL — Python isinstance check, not truthiness). */
        if (is_user && !is_summary && is_plain_text && prev_mergeable) {
            /* merge into previous */
            json_t *last = json_get(merged, merged->c.count - 1);
            /* drop_stale_api_content: pop the api_content sidecar */
            json_obj_del(last, "api_content");
            const char *new_c = mc->str_val;
            char *joined;
            /* Python: prev_content + "\n\n" + new_content if both truthy,
             * else (prev_content or new_content). */
            if (prev_content_len > 0 && new_c && *new_c) {
                joined = malloc(prev_content_len + strlen(new_c) + 3);
                snprintf(joined, prev_content_len + strlen(new_c) + 3,
                         "%s\n\n%s", prev_content, new_c);
            } else {
                joined = strdup(prev_content_len > 0 ? prev_content
                                                     : (new_c ? new_c : ""));
            }
            json_set(last, "content", json_string(joined));
            free(joined);
            prev_content = json_get_str(last, "content", "");
            prev_content_len = prev_content ? strlen(prev_content) : 0;
            /* prev_mergeable stays true (still a user plain-text msg) */
        } else {
            json_append(merged, json_copy(msg));
            prev_mergeable = is_user && !is_summary && is_plain_text;
            if (prev_mergeable) {
                prev_content = json_get_str(msg, "content", "");
                prev_content_len = prev_content ? strlen(prev_content) : 0;
            } else {
                prev_content = NULL;
                prev_content_len = 0;
            }
        }
    }
    return (int)merged->c.count;
}

/* _db_persisted marker (agent/context_compressor.py module literal) is now
 * shared via context_compressor_constants.h (CC_DB_PERSISTED_MARKER). */

/* PoP: cc_fresh_compaction_message_copy @ agent/context_compressor.py:_fresh_compaction_message_copy */
/* Copy a message for compaction assembly without persistence markers
 * (_db_persisted stripped). Caller frees the returned json_t*. */
json_t *cc_fresh_compaction_message_copy(const json_t *msg) {
    if (!msg || msg->type != JSON_OBJECT) return json_copy(msg);
    json_t *fresh = json_copy(msg);
    if (!fresh) return NULL;
    json_obj_del(fresh, CC_DB_PERSISTED_MARKER);
    return fresh;
}

/* PoP: cc_strip_persistence_markers @ agent/context_compressor.py:_strip_persistence_markers */
/* Enforce the compaction invariant: no assembled message carries a persistence
 * marker. Mutates in place. Returns count of strips performed. */
int cc_strip_persistence_markers(json_t *messages) {
    if (!messages || messages->type != JSON_ARRAY) return 0;
    int stripped = 0;
    int n = (int)json_len(messages);
    for (int i = 0; i < n; i++) {
        json_t *msg = json_get(messages, (size_t)i);
        if (!msg || msg->type != JSON_OBJECT) continue;
        if (json_obj_get(msg, CC_DB_PERSISTED_MARKER)) {
            if (json_obj_del(msg, CC_DB_PERSISTED_MARKER))
                stripped++;
        }
    }
    return stripped;
}


/* ── batch 5: standalone handoff + user-turn predicates (pure) ─────────── */

/* PoP: cc_handoff_carries_live_user_content @ agent/context_compressor.py:_handoff_carries_live_user_content */
/* True when a summary-bearing row still carries a live user ask after the handoff is stripped. */
bool cc_handoff_carries_live_user_content(const json_t *message) {
    /* `isinstance(message, dict) and ContextCompressor._strip_context_summary_handoff_message(message) is not None`
     * -- no summary pre-check: the strip already answers "a copy" for a non-handoff row. Callers pass rows they have
     * already classified, and the pre-check used to hide the standalone case behind the strip's copy fallback. */
    if (!message || message->type != JSON_OBJECT) return false;
    json_t *stripped = cc_strip_context_summary_handoff_message(message);
    int carries = stripped != NULL;
    if (stripped) json_free(stripped);
    return carries;
}

/* PoP: handoff @ agent/context_compressor.py:reference_handoff_would_drive_next_model_call */
/* True when the next model call would be driven ONLY by a handoff (no real
 * user/tool continuation after the last driving summary handoff). */
bool cc_reference_handoff_would_drive_next_model_call(const json_t *messages) {
    if (!messages || messages->type != JSON_ARRAY) return false;
    size_t n = json_len(messages);
    if (n == 0) return false;
    long last_driving_handoff = -1;
    for (size_t i = 0; i < n; i++) {
        json_t *msg = json_get(messages, i);
        if (!msg || msg->type != JSON_OBJECT) continue;
        if (!cc_is_compaction_summary_message(msg)) continue;
        /* A MERGED handoff delivered as a finished assistant reply (finish_reason "stop", no tool_calls) is the
         * model's own answer, not a row still carrying the user's ask: it must not be skipped as a driver. */
        int merged_completed_assistant = 0;
        const char *role = json_get_str(msg, "role", NULL);
        if (role && strcmp(role, "assistant") == 0) {
            char *cls = cc_classify_summary_content(json_obj_get(msg, "content"));
            int merged = cls && strcmp(cls, "merged") == 0;
            if (cls) free(cls);
            const char *finish = json_get_str(msg, "finish_reason", NULL);
            json_t *tc = json_obj_get(msg, "tool_calls");
            int has_calls = tc && tc->type != JSON_NULL && !(tc->type == JSON_BOOL && !tc->bool_val) &&
                            !(tc->type == JSON_ARRAY && json_len(tc) == 0);
            merged_completed_assistant = merged && finish && strcmp(finish, "stop") == 0 && !has_calls;
        }
        /* Embedded live ask or pending tool_calls -> not a sole-handoff driver. */
        if (!(cc_handoff_carries_live_user_content(msg) && !merged_completed_assistant))
            last_driving_handoff = (long)i;
    }
    if (last_driving_handoff < 0) return false;
    for (size_t i = (size_t)last_driving_handoff + 1; i < n; i++) {
        json_t *msg = json_get(messages, i);
        if (!msg || msg->type != JSON_OBJECT) continue;
        const char *role = json_get_str(msg, "role", NULL);
        if (role && strcmp(role, "tool") == 0) return false;
        json_t *tc = json_obj_get(msg, "tool_calls");
        int has_calls = tc && tc->type != JSON_NULL && !(tc->type == JSON_BOOL && !tc->bool_val) &&
                        !(tc->type == JSON_ARRAY && json_len(tc) == 0);
        if (role && strcmp(role, "assistant") == 0 && has_calls) return false;
        if (cc_is_actionable_user_turn(msg) && !cc_is_synthetic_compression_user_turn(msg)) return false;
        if (cc_is_compaction_summary_message(msg) && cc_handoff_carries_live_user_content(msg)) return false;
    }
    return true;
}

/* PoP: marker @ agent/context_compressor.py:is_user_originated_turn */
/* True for a genuine human user turn: role==user AND not a synthetic
 * compression/continuation marker (those are internal scaffolding, not a
 * real prompt the live model should answer). Delegates to the classmethod
 * equivalents ported in this TU (cc_is_synthetic_compression_user_turn,
 * cc_is_context_summary_message). */
bool cc_is_user_originated_turn(const json_t *message) {
    if (!message || message->type != JSON_OBJECT) return false;
    const char *role = json_get_str(message, "role", "");
    if (strcmp(role, "user") != 0) return false;
    if (cc_is_synthetic_compression_user_turn(message)) return false;
    return true;
}

/* PoP: bool @ agent/context_compressor.py:_is_nonempty_user_turn */
/* A user turn with non-whitespace content that is not a synthetic
 * compression/summary marker. Mirrors the module-level staticmethod:
 *   role == "user" and bool(_content_text_for_contains(content).strip())
 * plus the synthetic-summary exclusion so empty/placeholder user rows
 * (e.g. compression continuation markers) are not counted as real turns. */
bool cc_is_nonempty_user_turn(const json_t *message) {
    if (!message || message->type != JSON_OBJECT) return false;
    const char *role = json_get_str(message, "role", "");
    if (strcmp(role, "user") != 0) return false;
    if (cc_is_synthetic_compression_user_turn(message)) return false;
    json_t *content = json_obj_get(message, "content");
    if (!content) return false;
    char *text = context_compressor_content_text(content);
    bool nonempty = false;
    if (text) {
        for (const char *p = text; *p; p++)
            if (!isspace((unsigned char)*p)) { nonempty = true; break; }
        free(text);
    }
    return nonempty;
}

/* PoP: reasoning_details_text_chars @ agent/context_compressor.py:_reasoning_details_text_chars */
/* Textual thinking chars inside a reasoning_details envelope; opaque envelope
 * blobs (signatures, redacted data, encrypted payloads) are skipped. */
int cc_reasoning_details_text_chars(const json_t *value) {
    if (!value) return 0;
    if (value->type == JSON_STRING) {
        const char *s = json_get_str(value, "", "");
        return (int)strlen(s);
    }
    if (value->type == JSON_NULL) return 0;
    int total = 0;
    static const char *KEYS[3] = {"thinking", "text", "summary"};
    if (value->type == JSON_OBJECT) {
        for (int k = 0; k < 3; k++) {
            json_t *v = json_obj_get(value, KEYS[k]);
            if (v && v->type == JSON_STRING)
                total += (int)strlen(v->str_val ? v->str_val : "");
        }
        return total;
    }
    if (value->type != JSON_ARRAY) return 0;
    int n = (int)json_len(value);
    for (int i = 0; i < n; i++) {
        json_t *item = json_get(value, (size_t)i);
        if (!item) continue;
        if (item->type == JSON_STRING) {
            total += (int)strlen(json_get_str(item, "", ""));
        } else if (item->type == JSON_OBJECT) {
            for (int k = 0; k < 3; k++) {
                json_t *v = json_obj_get(item, KEYS[k]);
                if (v && v->type == JSON_STRING)
                    total += (int)strlen(v->str_val ? v->str_val : "");
            }
        }
    }
    return total;
}

/* ── batch 6: stateful compression-guard + preflight trackers ───────────── */
/* These mirror the ContextCompressor instance methods. They operate on small
 * value structs so the math is unit-testable without the full agent handle. */

/* Timeout cooldown ladder (seconds) — mirrors _TIMEOUT_COOLDOWN_LADDER. */
static const unsigned int CC_TIMEOUT_COOLDOWN_LADDER[] = { 60, 300, 900 };
#define CC_TIMEOUT_COOLDOWN_LADDER_LEN \
    (int)(sizeof(CC_TIMEOUT_COOLDOWN_LADDER) / sizeof(CC_TIMEOUT_COOLDOWN_LADDER[0]))

static double cc_monotonic_seconds(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

/* PoP: cc_record_timeout_failure @ agent/context_compressor.py:record_timeout_failure */
void cc_record_timeout_failure(cc_compression_guards_t *g, const char *error) {
    if (!g) return;
    g->consecutive_timeout_failures++;
    if (g->consecutive_timeout_failures > CC_TIMEOUT_COOLDOWN_LADDER_LEN)
        g->consecutive_timeout_failures = CC_TIMEOUT_COOLDOWN_LADDER_LEN;
    unsigned int cooldown = CC_TIMEOUT_COOLDOWN_LADDER[g->consecutive_timeout_failures - 1];
    g->summary_failure_cooldown_until = cc_monotonic_seconds() + (double)cooldown;
    if (error) {
        free(g->last_summary_error);
        g->last_summary_error = strdup(error);
    }
}

/* superseded by flow port (PoP credit moved there; wave13 DUP fix) */
char *cc_compression_block_reason(const cc_compression_guards_t *g) {
    if (!g) return NULL;
    double remaining = g->summary_failure_cooldown_until - cc_monotonic_seconds();
    if (remaining > 0.0) {
        char buf[64];
        snprintf(buf, sizeof(buf), "cooldown:%d", (int)(remaining + 0.5));
        return strdup(buf);
    }
    if (g->ineffective_compression_count >= 2 || g->fallback_compression_streak >= 2)
        return strdup("ineffective");
    return NULL;
}

/* superseded by flow port (PoP credit moved there; wave13 DUP fix) */
bool cc_automatic_compression_blocked(const cc_compression_guards_t *g) {
    return cc_compression_block_reason(g) != NULL;
}

/* superseded by flow port (PoP credit moved there; wave13 DUP fix) */
bool cc_should_compress_info(const cc_compression_guards_t *g, long prompt_tokens,
                             long threshold_tokens, bool *out_should, char **out_reason) {
    if (out_should) *out_should = false;
    if (out_reason) *out_reason = NULL;
    if (prompt_tokens < threshold_tokens) return false;
    char *reason = cc_compression_block_reason(g);
    if (reason) {
        if (out_reason) *out_reason = reason;
        else free(reason);
        return true; /* over threshold but blocked */
    }
    if (out_should) *out_should = true;
    return true;
}

/* note_request_rough_estimate / should_defer_preflight_to_real_usage are
 * intentionally NOT re-declared here: port_context_compressor_ports.c owns
 * the canonical PoP-tagged implementations (cc_should_defer_preflight_to_real_usage
 * is a real gate there). The cc_request_tracker_t math above is available for
 * the canonical version to adopt if it wants the projection-based variant. */

/* ── batch 7: module-level pure helpers (previously REAL_GAP) ───────────── */

/* PoP: template_visible_role @ agent/context_compressor.py:_template_visible_role */
/* Role as counted by strict chat-template alternation checks. Returns NULL for
 * messages the alternation check skips (tool results, and assistant messages
 * carrying tool_calls). */
const char *cc_template_visible_role(const json_t *message) {
    if (!message || message->type != JSON_OBJECT) return NULL;
    const json_t *role_v = json_obj_get(message, "role");
    if (!role_v) return NULL; /* Python .get("role") -> None, returned as-is */
    const char *role = json_get_str(message, "role", "");
    if (strcmp(role, "tool") == 0) return NULL;
    if (strcmp(role, "assistant") == 0 && json_obj_get(message, "tool_calls"))
        return NULL;
    return role;
}

/* PoP: cc_is_clarify_non_response_sentinel @ agent/context_compressor.py:_is_clarify_non_response_sentinel */
/* True when a clarify user_response is runtime sentinel prose (timeout /
 * no-user), not an actual user answer. For lists, ANY sentinel item poisons
 * the whole response. */
static const char *CC_CLARIFY_NON_RESPONSE_PREFIXES[] = {
    "The user did not provide a response",
    "[user did not respond",
    "[clarify prompt could not be delivered",
    "[oneshot mode:",
    NULL,
};

bool cc_is_clarify_non_response_sentinel(const json_t *response) {
    if (!response) return false;
    if (response->type == JSON_STRING) {
        const char *s = json_get_str(response, "", "");
        while (*s && isspace((unsigned char)*s)) s++;
        for (int i = 0; CC_CLARIFY_NON_RESPONSE_PREFIXES[i]; i++)
            if (strncmp(s, CC_CLARIFY_NON_RESPONSE_PREFIXES[i],
                        strlen(CC_CLARIFY_NON_RESPONSE_PREFIXES[i])) == 0)
                return true;
        return false;
    }
    if (response->type == JSON_ARRAY) {
        int n = (int)json_len(response);
        for (int i = 0; i < n; i++) {
            json_t *item = json_get(response, (size_t)i);
            if (!item || item->type != JSON_STRING) continue;
            const char *s = json_get_str(item, "", "");
            while (*s && isspace((unsigned char)*s)) s++;
            for (int k = 0; CC_CLARIFY_NON_RESPONSE_PREFIXES[k]; k++)
                if (strncmp(s, CC_CLARIFY_NON_RESPONSE_PREFIXES[k],
                            strlen(CC_CLARIFY_NON_RESPONSE_PREFIXES[k])) == 0)
                    return true;
        }
        return false;
    }
    return false;
}

/* superseded by flow port (PoP credit moved there; wave13 DUP fix) */
/* Index of the newest assistant message, or -1. */
int cc_last_assistant_index(const json_t *messages) {
    if (!messages || messages->type != JSON_ARRAY) return -1;
    int n = (int)json_len(messages);
    for (int i = n - 1; i >= 0; i--) {
        json_t *msg = json_get(messages, (size_t)i);
        if (msg && msg->type == JSON_OBJECT &&
            strcmp(json_get_str(msg, "role", ""), "assistant") == 0)
            return i;
    }
    return -1;
}

/* superseded by flow port (PoP credit moved there; wave13 DUP fix) */
/* Strip stale per-turn replay items (codex_reasoning_items) from assistant
 * messages belonging to turns older than the active one. Turn boundary is the
 * LAST USER message; everything after it keeps its items. Native compaction
 * checkpoints (type=="compaction") are exempt. Mutates in place; returns the
 * count of messages pruned. */
static const char *CC_STALE_REPLAY_PRUNE_KEYS[] = {
    "codex_reasoning_items",
    NULL,
};

int cc_prune_stale_reasoning_replay(json_t *messages) {
    if (!messages || messages->type != JSON_ARRAY) return 0;
    int n = (int)json_len(messages);
    int last_user_idx = -1;
    for (int i = n - 1; i >= 0; i--) {
        json_t *msg = json_get(messages, (size_t)i);
        if (msg && msg->type == JSON_OBJECT &&
            strcmp(json_get_str(msg, "role", ""), "user") == 0) {
            last_user_idx = i;
            break;
        }
    }
    if (last_user_idx < 0) return 0; /* fail open toward correctness */

    int pruned = 0;
    for (int i = 0; i < last_user_idx; i++) {
        json_t *msg = json_get(messages, (size_t)i);
        if (!msg || msg->type != JSON_OBJECT) continue;
        if (strcmp(json_get_str(msg, "role", ""), "assistant") != 0) continue;
        for (int k = 0; CC_STALE_REPLAY_PRUNE_KEYS[k]; k++) {
            json_t *items = json_obj_get(msg, CC_STALE_REPLAY_PRUNE_KEYS[k]);
            if (!items || items->type != JSON_ARRAY || json_len(items) == 0)
                continue;
            int in = (int)json_len(items);
            int kept_count = 0;
            json_t *kept = json_array();
            if (!kept) continue;
            for (int j = 0; j < in; j++) {
                json_t *item = json_get(items, (size_t)j);
                if (item && item->type == JSON_OBJECT &&
                    strcmp(json_get_str(item, "type", ""), "compaction") == 0) {
                    json_append(kept, json_copy(item));
                    kept_count++;
                }
            }
            if (kept_count == in) {
                json_free(kept);
                continue; /* nothing stale in this sidecar */
            }
            if (kept_count > 0)
                json_set(msg, CC_STALE_REPLAY_PRUNE_KEYS[k], kept);
            else {
                json_free(kept);
                json_obj_del(msg, CC_STALE_REPLAY_PRUNE_KEYS[k]);
            }
            pruned++;
        }
    }
    return pruned;
}




/* ── batch 8: ContextCompressor budget property accessors (pure math) ──── */
/* These re-implement the Python @property getters/setters as pure functions
 * over cc_compressor_budget_t, reusing the threshold-math helpers above. The
 * ContextCompressor struct (in the orchestration TU) owns a budget_t; these
 * let it delegate the lazy-resolution math without duplicating logic. */

/* PoP: cc_budget_resolve_context_length @ agent/context_compressor.py:_resolve_context_length */
long cc_budget_resolve_context_length(cc_compressor_budget_t *b) {
    if (!b) return -1;
    if (b->resolved_context_length != -1)
        return b->resolved_context_length;
    b->resolved_context_length = get_model_context_length(
        b->model, b->base_url, b->api_key,
        b->config_context_length, b->provider);
    /* Small-context threshold floor (raise-only). */
    b->threshold_percent = cc_effective_threshold_percent(
        b->resolved_context_length, b->base_threshold_percent);
    return b->resolved_context_length;
}

/* PoP: cc_budget_context_length_get @ agent/context_compressor.py:context_length */
long cc_budget_context_length_get(cc_compressor_budget_t *b) {
    return cc_budget_resolve_context_length(b);
}

/* context_length.setter — invalidate derived budgets unless same value. */
void cc_budget_context_length_set(cc_compressor_budget_t *b, long value) {
    if (!b) return;
    if (value == b->resolved_context_length) return; /* no-op guard (#32221) */
    b->resolved_context_length = value;
    double base = b->base_threshold_percent;
    if (base != 0.0) /* bare test instances never ran __init__ */
        b->threshold_percent = cc_effective_threshold_percent(value, base);
    b->threshold_tokens = -1;
    b->tail_token_budget = -1;
    b->max_summary_tokens = -1;
}

/* PoP: cc_budget_threshold_tokens_get @ agent/context_compressor.py:threshold_tokens */
long cc_budget_threshold_tokens_get(cc_compressor_budget_t *b) {
    if (!b) return -1;
    if (b->threshold_tokens != -1) return b->threshold_tokens;
    cc_budget_resolve_context_length(b); /* sets floored threshold_percent */
    b->threshold_tokens = cc_compute_threshold_tokens(
        b->resolved_context_length, b->threshold_percent, b->max_tokens);
    b->threshold_tokens = cc_apply_threshold_tokens_cap(
        b->threshold_tokens, b->threshold_tokens_cap, b->resolved_context_length);
    return b->threshold_tokens;
}
void cc_budget_threshold_tokens_set(cc_compressor_budget_t *b, long value) {
    if (b) b->threshold_tokens = value;
}

/* PoP: cc_budget_tail_token_budget_get @ agent/context_compressor.py:tail_token_budget */
long cc_budget_tail_token_budget_get(cc_compressor_budget_t *b) {
    if (!b) return -1;
    if (b->tail_token_budget != -1) return b->tail_token_budget;
    b->tail_token_budget =
        (long)(cc_budget_threshold_tokens_get(b) * b->summary_target_ratio);
    return b->tail_token_budget;
}
void cc_budget_tail_token_budget_set(cc_compressor_budget_t *b, long value) {
    if (b) b->tail_token_budget = value;
}

/* PoP: cc_budget_max_summary_tokens_get @ agent/context_compressor.py:max_summary_tokens */
long cc_budget_max_summary_tokens_get(cc_compressor_budget_t *b) {
    if (!b) return -1;
    if (b->max_summary_tokens != -1) return b->max_summary_tokens;
    long ctx = cc_budget_resolve_context_length(b);
    long by_ratio = (long)(ctx * 0.05);
    long ceiling = CC_MAX_SUMMARY_TOKENS_CEILING; /* 10,000 — _SUMMARY_TOKENS_CEILING */
    b->max_summary_tokens = by_ratio < ceiling ? by_ratio : ceiling;
    return b->max_summary_tokens;
}
void cc_budget_max_summary_tokens_set(cc_compressor_budget_t *b, long value) {
    if (b) b->max_summary_tokens = value;
}

/* ── note_request_rough_estimate (canonical impl, pure tracker math) ───── */
/* PoP: cc_note_request_rough_estimate @ agent/context_compressor.py:note_request_rough_estimate */
void cc_note_request_rough_estimate(cc_request_tracker_t *t, long rough_tokens) {
    if (!t) return;
    if (rough_tokens < 0) rough_tokens = 0;
    t->pending_request_rough_tokens = rough_tokens;
}

/* ── batch 4: micro-compaction marker helpers (cc_-prefixed wrappers) ───── */
/* These cc_-prefixed wrappers are the call surface the orchestration layer
 * (port_agent_context_compressor.c) uses; each delegates to the faithful
 * underscore-prefixed leaf port. */

/* PoP: render_micro_marker_content @ agent/micro_compaction.py:_render_micro_marker_content */
char *cc_render_micro_marker_content(const char *summary_text) {
    return render_micro_marker_content(summary_text);
}

/* PoP: rolling_summary_from_marker @ agent/micro_compaction.py:_rolling_summary_from_marker */
char *cc_rolling_summary_from_marker(const char *content) {
    return rolling_summary_from_marker(content);
}

/* PoP: cc_cursor_after_splice @ agent/micro_compaction.py:_cursor_after_splice */
int cc_cursor_after_splice(const json_t *result, int fallback) {
    /* Scan backwards for a micro-compaction summary marker; return its index+1.
     * Falls back to `fallback` when none is found (mirrors the Python: the
     * marker row, if present, is the last summary marker's successor). */
    if (!result || result->type != JSON_ARRAY) return fallback;
    int n = (int)json_len(result);
    for (int i = n - 1; i >= 0; i--) {
        json_t *m = json_get(result, (size_t)i);
        if (m && m->type == JSON_OBJECT &&
            json_obj_get(m, CC_COMPRESSED_SUMMARY_METADATA_KEY) &&
            json_obj_get(m, CC_MICRO_COMPACT_MARKER_KEY))
            return i + 1;
    }
    return fallback;
}

/* PoP: cc_merge_adjacent_user_turns @ agent/micro_compaction.py:_merge_adjacent_user_turns */
json_t *cc_merge_adjacent_user_turns(const json_t *result) {
    json_t *m = NULL;
    int rc = merge_adjacent_user_turns((json_t *)result, &m);
    (void)rc;
    return m ? m : json_array(); /* return empty array on failure, matching caller's `merged ? merged : json_array()` */
}

/* ── salvage_grown_transcript ─────────────────────────────────────────────── */

/* _PRUNED_TOOL_PLACEHOLDER @ agent/context_compressor.py:673 */
#define CC_PRUNED_TOOL_PLACEHOLDER "[Old tool output cleared to save context space]"
/* _PRUNE_MIN_CHARS @ agent/context_compressor.py:679 */
#define CC_PRUNE_MIN_CHARS 200
/* _SALVAGE_SUMMARY_MAX_CHARS @ agent/context_compressor.py:354 */
#define CC_SALVAGE_SUMMARY_MAX_CHARS 8000
/* _SALVAGE_KEEP_RECENT_TOOLS @ agent/context_compressor.py:355 */
#define CC_SALVAGE_KEEP_RECENT_TOOLS 2
/* _PRUNED_SKILL_RELOAD_NOTICE_HEADER @
 * agent/conversation_compression.py:2036 (imported by the Python fn). */
#define CC_PRUNED_SKILL_RELOAD_NOTICE_HEADER \
    "[Skills pruned during compression — reload before acting on these tasks]"

/* superseded by flow port (PoP credit moved there; wave13 DUP fix) */
 /* Only cap a standalone handoff summary. */
static bool cc_looks_like_compaction_summary(const json_t *msg, const char *content)
{
    size_t clen = strlen(content);
    const char *tail = content + clen;
    while (tail > content && isspace((unsigned char)tail[-1])) tail--;
    size_t marker_len = strlen(CC_SUMMARY_END_MARKER);
    if ((size_t)(tail - content) < marker_len ||
        memcmp(tail - marker_len, CC_SUMMARY_END_MARKER, marker_len) != 0)
        return false;
    if (strncmp(content, CC_MERGED_PRIOR_CONTEXT_HEADER,
                strlen(CC_MERGED_PRIOR_CONTEXT_HEADER)) == 0)
        return false;
    /* Tool messages are handled exclusively by the stub/keep-recent pass. */
    if (!json_is_object(msg)) return false;
    const char *role = json_string_value(json_obj_get((json_t *)msg, "role"));
    bool has_meta = json_obj_get((json_t *)msg, CC_COMPRESSED_SUMMARY_METADATA_KEY) != NULL;
    if (role && strcmp(role, "tool") == 0) return false;
    if (role && (strcmp(role, "user") == 0 || strcmp(role, "assistant") == 0) &&
        !has_meta)
        return false;
    char head[281];
    snprintf(head, sizeof head, "%s", content);
    return has_meta ||
           strstr(head, "CONTEXT COMPACTION") != NULL ||
           strstr(head, "[CONTEXT COMPACTION]") != NULL ||
           strstr(head, "Conversation Summary") != NULL;
}

/* superseded by flow port (PoP credit moved there; wave13 DUP fix) */
 /* Last-resort shrink of the synthetic todo
 * snapshot row (keep the coupled pruned-skill reload notice, else drop it). */
static void cc_salvage_reduce_todo_snapshot(json_t *out)
{
    if (!json_is_array(out)) return;
    for (int i = (int)json_array_size(out) - 1; i >= 0; i--) {
        json_t *msg = json_get(out, (size_t)i);
        if (!msg || msg->type != JSON_OBJECT) continue;
        json_t *synthetic = json_obj_get(msg, "_todo_snapshot_synthetic");
        const char *role = json_string_value(json_obj_get(msg, "role"));
        if (!synthetic || !json_bool_value(synthetic)) continue;
        if (!role || strcmp(role, "user") != 0) continue;
        json_t *content_v = json_obj_get(msg, "content");
        const char *content = json_is_string(content_v) ? content_v->str_val : NULL;
        const char *notice = content ? strstr(content, CC_PRUNED_SKILL_RELOAD_NOTICE_HEADER) : NULL;
        if (content && notice) {
            /* msg["content"] = content[notice_idx:] */
            json_set(msg, "content", json_string(notice));
        } else {
            json_array_remove(out, (size_t)i);
        }
        return;
    }
}

/* superseded by flow port (PoP credit moved there; wave13 DUP fix) */
json_t *salvage_grown_transcript(const json_t *original,
                                 const json_t *candidate,
                                 long budget_in)
{
    if (!json_is_array(candidate) || json_array_size(candidate) == 0) return NULL;
    if (!json_is_array(original) || json_array_size(original) == 0) return NULL;

    long budget = budget_in;
    if (budget < 0) {
        budget = estimate_messages_tokens_rough(original);   /* None → rough est */
    }
    if (budget <= 0) return NULL;

    /* Deep-copy the candidate so we mutate copies only. */
    json_t *out = json_copy(candidate);
    if (!out || out->type != JSON_ARRAY) { json_free(out); return NULL; }

    int tool_indices[4096];
    int n_tools = 0;
    int last_assistant_idx = -1;
    size_t total = json_array_size(out);
    for (size_t i = 0; i < total; i++) {
        json_t *msg = json_get(out, i);
        if (!msg || msg->type != JSON_OBJECT) continue;
        const char *role = json_string_value(json_obj_get(msg, "role"));
        if (!role) continue;
        if (strcmp(role, "tool") == 0 && n_tools < 4096) {
            tool_indices[n_tools++] = (int)i;
        } else if (strcmp(role, "assistant") == 0) {
            last_assistant_idx = (int)i;
        }
    }
    /* keep_tools = last _SALVAGE_KEEP_RECENT_TOOLS tool indices */
    int keep_start = n_tools > CC_SALVAGE_KEEP_RECENT_TOOLS
                         ? n_tools - CC_SALVAGE_KEEP_RECENT_TOOLS : 0;

    static const char *const SALVAGE_REASONING_KEYS[] = {
        "reasoning", "reasoning_content", "reasoning_details",
    };

    for (size_t index = 0; index < total; index++) {
        json_t *msg = json_get(out, index);
        if (!msg || msg->type != JSON_OBJECT) continue;
        const char *role = json_string_value(json_obj_get(msg, "role"));

        if (role && strcmp(role, "assistant") == 0 &&
            (int)index != last_assistant_idx) {
            for (size_t k = 0; k < 3; k++)
                json_object_del(msg, SALVAGE_REASONING_KEYS[k]);
        }
        bool kept = false;
        if (role && strcmp(role, "tool") == 0) {
            for (int k = keep_start; k < n_tools; k++)
                if (tool_indices[k] == (int)index) { kept = true; break; }
        }
        if (role && strcmp(role, "tool") == 0 && !kept) {
            json_t *cv = json_obj_get(msg, "content");
            const char *c = json_is_string(cv) ? cv->str_val : NULL;
            if (c && (long)strlen(c) > CC_PRUNE_MIN_CHARS)
                json_set(msg, "content", json_string(CC_PRUNED_TOOL_PLACEHOLDER));
        }
        json_t *cv = json_obj_get(msg, "content");
        const char *c = json_is_string(cv) ? cv->str_val : NULL;
        if (c && (long)strlen(c) > CC_SALVAGE_SUMMARY_MAX_CHARS &&
            cc_looks_like_compaction_summary(msg, c)) {
            size_t cap = CC_SALVAGE_SUMMARY_MAX_CHARS;
            char *trunc = (char *)malloc(cap + 160);
            if (trunc) {
                size_t end = cap;
                while (end > 0 && isspace((unsigned char)c[end - 1])) end--;
                memcpy(trunc, c, end);
                strcpy(trunc + end,
                       "\n…[summary truncated so compaction can shrink]\n\n"
                       CC_SUMMARY_END_MARKER);
                json_set(msg, "content", json_string(trunc));
                free(trunc);
            }
        }
    }

    /* Heavier codex replay sidecars — proven prune with its safety boundary. */
    cc_prune_stale_reasoning_replay(out);

    if ((long)estimate_messages_tokens_rough(out) >= budget)
        cc_salvage_reduce_todo_snapshot(out);

    bool any_user = false;
    for (size_t i = 0; i < json_array_size(out); i++) {
        json_t *m = json_get(out, i);
        if (m && m->type == JSON_OBJECT) {
            const char *r = json_string_value(json_obj_get(m, "role"));
            if (r && strcmp(r, "user") == 0) { any_user = true; break; }
        }
    }
    if (!any_user) { json_free(out); return NULL; }
    if ((long)estimate_messages_tokens_rough(out) < budget) return out;
    json_free(out);
    return NULL;
}

/* ── compaction-summary public API + handoff projection ────────────────── */

#define CC_MERGED_SUMMARY_DELIMITER \
    "[END OF PRIOR CONTEXT — COMPACTION SUMMARY BELOW]"
#define CC_SUMMARY_END_MARKER \
    "--- END OF CONTEXT SUMMARY — respond to the message below, not the summary above ---"

extern int cc_is_context_summary_content(const json_t *content);
extern int cc_has_compressed_summary_metadata(const json_t *message);

/* helper: JSON string from a length-bounded slice */
static json_t *cc_json_string_slice(const char *s, size_t len)
{
    char *tmp = strndup(s, len);
    if (!tmp) return NULL;
    json_t *out = json_string(tmp);
    free(tmp);
    return out;
}

/* PoP: is_compaction_summary_message @ agent/context_compressor.py
 * True when the message is a context-compaction handoff summary. Prefers
 * the in-process metadata marker, falls back to content heuristics (the
 * marker does not survive all wire/store round-trips). */
bool cc_is_compaction_summary_message(const json_t *message)
{
    if (!message) return false;
    if (message->type == JSON_OBJECT) {
        if (cc_has_compressed_summary_metadata(message)) return true;
        json_t *content = json_obj_get(message, "content");
        if (cc_is_context_summary_content(content)) return true;
        /* #132934: "Paraphrased echoes are model output; a user pasting the marker stays a user turn"
         * (session_rules/turns.py:591-594) -- only a finished assistant text reply may carry one. */
        if (!cc_may_carry_paraphrased_handoff(message)) return false;
        char *text = cc_content_text_for_contains(content);
        if (!text) return false;
        char *p = text;
        while (*p && isspace((unsigned char)*p)) p++;
        int hit = cc_is_paraphrased_handoff_head(p);
        free(text);
        return hit;
    }
    return cc_is_context_summary_content(message);      /* non-dict: the public wrapper checks the content itself */
}

/* PoP: _handoff_only_content @ agent/context_compressor.py:_handoff_only_content */
 /* Project summary-bearing content to the synthetic handoff alone.
 * String case: after MERGED delimiter, up to and including SUMMARY_END_MARKER
 * when present; list case: first delimiter-bearing text part rewritten to the
 * summary suffix (later parts never retained). Returns a new json_t or NULL
 * on OOM. Caller frees. */
json_t *cc_handoff_only_content(const json_t *content)
{
    if (!content) return NULL;

    if (content->type == JSON_STRING && content->str_val) {
        const char *d = strstr(content->str_val, CC_MERGED_SUMMARY_DELIMITER);
        if (!d) return json_string(content->str_val);
        const char *suffix = d + strlen(CC_MERGED_SUMMARY_DELIMITER);
        while (*suffix == ' ' || *suffix == '\t' || *suffix == '\n') suffix++;
        const char *marker = strstr(suffix, CC_SUMMARY_END_MARKER);
        size_t len = marker ? (size_t)(marker - suffix) + strlen(CC_SUMMARY_END_MARKER)
                            : strlen(suffix);
        return cc_json_string_slice(suffix, len);
    }

    /* string helper for the suffix slice */
    if (content->type != JSON_ARRAY) return json_copy(content);

    for (size_t k = 0; k < json_len(content); k++) {
        json_t *item = json_get(content, k);
        const char *text = NULL;
        if (item && item->type == JSON_STRING) text = item->str_val;
        else if (item && item->type == JSON_OBJECT)
            text = json_get_str(item, "text", NULL);
        if (!text || !strstr(text, CC_MERGED_SUMMARY_DELIMITER)) continue;

        const char *d = strstr(text, CC_MERGED_SUMMARY_DELIMITER);
        const char *suffix = d + strlen(CC_MERGED_SUMMARY_DELIMITER);
        while (*suffix == ' ' || *suffix == '\t' || *suffix == '\n') suffix++;
        const char *marker = strstr(suffix, CC_SUMMARY_END_MARKER);
        size_t len = marker ? (size_t)(marker - suffix) + strlen(CC_SUMMARY_END_MARKER)
                            : strlen(suffix);
        if (len == 0) return json_new_array();

        json_t *out_item;
        if (item->type == JSON_OBJECT) {
            out_item = json_copy(item);
            json_set(out_item, "text", cc_json_string_slice(suffix, len));
            json_t *arr = json_new_array();
            json_append(arr, out_item);
            return arr;
        }
        out_item = cc_json_string_slice(suffix, len);
        json_t *arr = json_new_array();
        json_append(arr, out_item);
        return arr;
    }
    /* Force-user-leading layout: keep live content before SUMMARY_END_MARKER. */
    /* LIVE keeps the original content in that layout — pass through. */
    return json_copy(content);
}

/* PoP: retryable_user_text @ session_rules/turns.py:retryable_user_text */
 /* Lossless retry text or fail-closed error. Media/unknown parts and
 * annotated text parts are rejected (no attachment replay protocol).
 * Returns malloc'd text, or NULL with err filled. Caller frees. */
char *cc_retryable_user_text(const json_t *content, char *err, size_t errsz)
{
    char *text = NULL;
    if (!content) {
        snprintf(err, errsz, "retry does not support non-text content");
        return NULL;
    }
    if (content->type == JSON_STRING && content->str_val) {
        text = strdup(content->str_val);
    } else if (content->type == JSON_ARRAY) {
        size_t cap = 64, off = 0;
        text = malloc(cap);
        if (!text) { snprintf(err, errsz, "oom"); return NULL; }
        text[0] = '\0';
        for (size_t k = 0; k < json_len(content); k++) {
            json_t *part = json_get(content, k);
            if (part && part->type == JSON_STRING && part->str_val) {
                size_t pl = strlen(part->str_val);
                while (off + pl + 1 > cap) {
                    size_t nc = cap * 2;
                    char *g = realloc(text, nc);
                    if (!g) { free(text); return NULL; }
                    text = g; cap = nc;
                }
                memcpy(text + off, part->str_val, pl); off += pl; text[off] = '\0';
                continue;
            }
            if (!part || part->type != JSON_OBJECT) {
                free(text);
                snprintf(err, errsz, "retry does not support non-text content");
                return NULL;
            }
            const char *ptype = json_get_str(part, "type", NULL);
            bool ok_type = ptype && (strcmp(ptype, "text") == 0 ||
                                     strcmp(ptype, "input_text") == 0 ||
                                     strcmp(ptype, "output_text") == 0);
            if (!ok_type) {
                free(text);
                snprintf(err, errsz,
                         "retry does not support media or unknown content parts");
                return NULL;
            }
            /* reject annotated parts: keys beyond {type,text} */
            int extra = 0;
            for (size_t fk = 0; fk < part->c.count; fk++) {
                const char *mk = part->c.keys ? part->c.keys[fk] : NULL;
                if (mk && strcmp(mk, "type") != 0 && strcmp(mk, "text") != 0)
                    extra++;
            }
            if (extra) {
                free(text);
                snprintf(err, errsz,
                         "retry cannot losslessly flatten annotated text parts");
                return NULL;
            }
            const char *ptext = json_get_str(part, "text", NULL);
            if (!ptext) {
                free(text);
                snprintf(err, errsz, "retry text parts must contain text");
                return NULL;
            }
            size_t pl = strlen(ptext);
            while (off + pl + 1 > cap) {
                size_t nc = cap * 2;
                char *g = realloc(text, nc);
                if (!g) { free(text); return NULL; }
                text = g; cap = nc;
            }
            memcpy(text + off, ptext, pl); off += pl; text[off] = '\0';
        }
    } else {
        snprintf(err, errsz, "retry does not support non-text content");
        return NULL;
    }

    if (!text) return NULL;
    /* blank check */
    const char *s = text;
    while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r') s++;
    if (!*s) {
        free(text);
        snprintf(err, errsz, "retry found no text to send");
        return NULL;
    }
    return text;
}

/* ── tool-result image handling wrappers ───────────────────────────────── */

extern int cc_is_image_part(const json_t *part);
extern char *cc_strip_image_parts_from_parts(const char *parts_json);

/* PoP: _tool_content_has_images @ agent/context_compressor.py:_tool_content_has_images */
 /* Handles the unwrapped OpenAI part lists and the native
 * {_multimodal: true, content: [...]} envelope. */
bool cc_tool_content_has_images(const json_t *content)
{
    if (!content) return false;
    if (content->type == JSON_OBJECT) {
        json_t *mm = json_obj_get(content, "_multimodal");
        /* Python truthiness of the _multimodal flag. */
        int truthy = 0;
        if (mm) {
            switch (mm->type) {
            case JSON_BOOL: truthy = mm->bool_val ? 1 : 0; break;
            case JSON_NUMBER: truthy = mm->num_val != 0.0; break;
            case JSON_STRING: truthy = mm->str_val && mm->str_val[0] != '\0'; break;
            case JSON_ARRAY: truthy = mm->c.count > 0; break;
            case JSON_OBJECT: truthy = mm->c.count > 0; break;
            default: truthy = 0; break;
            }
        }
        if (truthy)
            return cc_content_has_images(json_obj_get(content, "content"));
    }
    return cc_content_has_images(content);
}

/* PoP: _strip_images_from_tool_msg @ agent/context_compressor.py:_strip_images_from_tool_msg */
 /* Copy of a tool message with image payloads replaced; NULL when nothing
 * strippable (caller leaves the message untouched). The returned copy
 * drops the stale api_content sidecar. */
json_t *cc_strip_images_from_tool_msg(const json_t *msg)
{
    if (!msg || msg->type != JSON_OBJECT) return NULL;
    json_t *content = json_obj_get(msg, "content");

    if (content && content->type == JSON_OBJECT) {
        json_t *mm = json_obj_get(content, "_multimodal");
        if (mm && mm->type == JSON_BOOL && mm->bool_val) {
            const char *summary = json_get_str(content, "text_summary", NULL);
            char buf[256];
            snprintf(buf, sizeof(buf), "[screenshot removed] %.200s",
                     summary && *summary ? summary
                                         : "[screenshot removed to save context]");
            json_t *copy = json_copy(msg);
            if (!copy) return NULL;
            json_set(copy, "content", json_string(buf));
            json_obj_del(copy, "api_content");
            return copy;
        }
    }

    /* OpenAI-style part list */
    char *stripped_json = NULL;
    if (content && content->type == JSON_ARRAY) {
        char *cj = json_serialize(content);
        if (cj) { stripped_json = cc_strip_image_parts_from_parts(cj); free(cj); }
    }
    if (!stripped_json) return NULL;
    json_t *stripped = json_parse(stripped_json, NULL);
    free(stripped_json);
    if (!stripped) return NULL;
    json_t *copy = json_copy(msg);
    if (!copy) { json_free(stripped); return NULL; }
    json_set(copy, "content", stripped);
    json_obj_del(copy, "api_content");
    return copy;
}

/* ── digest filtering ──────────────────────────────────────────────────── */

/* PoP: _LOW_SIGNAL_TOOL_RE @ agent/context_compressor.py:_LOW_SIGNAL_TOOL_RE */
 /* ^\{?\"?(?:output|status|success)\"?\s*[:=]?\s*\"?(?:|success|true|ok|0|\[])\"?\s*,?\s*
 * (?:\"exit_code\":\s*0)?\s*}?$  — bare-ack envelope detector. */
static bool cc_low_signal_tool_match(const char *s)
{
    const char *p = s;
    if (*p == '{') p++;
    if (*p == '"') p++;
    if (!(strncmp(p, "output", 6) == 0 || strncmp(p, "status", 6) == 0 ||
          strncmp(p, "success", 7) == 0))
        return false;
    p += strncmp(p, "success", 7) == 0 ? 7 : 6;
    if (*p == '"') p++;
    while (*p == ' ' || *p == '\t') p++;
    if (*p == ':' || *p == '=') { p++; while (*p==' '||*p=='\t') p++; }
    if (*p == '"') p++;
    /* value: empty | success | true | ok | 0 | [] */
    bool matched_value =
        *p == ',' || *p == '}' ||
        strncmp(p, "success", 7) == 0 || strncmp(p, "true", 4) == 0 ||
        strncmp(p, "ok", 2) == 0 || strncmp(p, "0", 1) == 0 ||
        strncmp(p, "[]", 2) == 0;
    if (!matched_value) return false;
    if (*p != ',' && *p != '}') {
        if (strncmp(p, "success", 7) == 0) p += 7;
        else if (strncmp(p, "true", 4) == 0) p += 4;
        else if (strncmp(p, "ok", 2) == 0) p += 2;
        else if (*p == '0') p += 1;
        else if (strncmp(p, "[]", 2) == 0) p += 2;
    }
    while (*p == ' ' || *p == '\t') p++;
    if (*p == ',') { p++; while (*p==' '||*p=='\t') p++; }
    /* optional "exit_code": 0 */
    if (strncmp(p, "\"exit_code\"\s*:\s*0", 6) == 0) {
        /* hand-check without regex: "exit_code" : 0 */
        if (strncmp(p, "\"exit_code\"", 11) == 0) {
            const char *q = p + 11;
            while (*q==' ') q++;
            if (*q==':') { q++; while (*q==' ') q++; if (*q=='0') p = q + 1; }
        }
    }
    while (*p == ' ' || *p == '\t') p++;
    if (*p == '}') p++;
    return *p == '\0';
}

/* PoP: _digest_worthy @ agent/context_compressor.py:_digest_worthy */
 /* Filter no-signal rows from digest input. Assistant/user always pass;
 * tool rows need >=80 chars and a non-low-signal head. */
bool cc_digest_worthy(const char *role, const char *content)
{
    if (!role || strcmp(role, "tool") != 0) return true;
    if (!content) content = "";
    const char *s = content;
    while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r') s++;
    const char *e = s + strlen(s);
    while (e > s && (e[-1]==' '||e[-1]=='\t'||e[-1]=='\n'||e[-1]=='\r')) e--;
    if ((size_t)(e - s) < 80) return false;
    char head[201];
    size_t n = (size_t)(e - s);
    if (n > 200) n = 200;
    memcpy(head, s, n); head[n] = '\0';
    return !cc_low_signal_tool_match(head);
}

/* ── split_user_originated_turn family ─────────────────────────────────── */

#define CC_SUMMARY_CARRIER_DURABLE_DISPLAY_METADATA_KEYS_SIZE 1
static const char *const CC_DURABLE_DISPLAY_KEYS[] = {"reactions", NULL};

/* PoP: split_user_originated_turn @ agent/context_compressor.py:split_user_originated_turn */
 /* Split a user row into hidden handoff scaffold + canonical live view.
 * out_handoff/out_live: set to the projected message or left NULL.
 * Returns nothing; callers pass &json_t* slots. */
void cc_split_user_originated_turn(const json_t *message,
                                   json_t **out_handoff,
                                   json_t **out_live)
{
    *out_handoff = NULL;
    *out_live = NULL;
    if (!message || message->type != JSON_OBJECT) return;

    const char *role = json_get_str(message, "role", "");
    if (strcmp(role, "user") != 0) return;

    bool is_summary = cc_is_compaction_summary_message(message) != 0;
    json_t *handoff = NULL;
    json_t *candidate = NULL;

    if (is_summary) {
        handoff = json_object();
        if (!handoff) return;
        json_set(handoff, "role", json_string("user"));
        json_set(handoff, "content",
                 cc_handoff_only_content(json_obj_get(message, "content")));
        json_set(handoff, CC_COMPRESSED_SUMMARY_METADATA_KEY, json_bool(true));
        json_set(handoff, "display_kind", json_string("hidden"));
        if (json_obj_get(message, CC_COMPRESSED_SUMMARY_HAS_USER_TURN_KEY))
            json_set(handoff, CC_COMPRESSED_SUMMARY_HAS_USER_TURN_KEY,
                     json_copy(json_obj_get(message,
                                            CC_COMPRESSED_SUMMARY_HAS_USER_TURN_KEY)));
        const char *display_kind = json_get_str(message, "display_kind", NULL);
        if (display_kind && strcmp(display_kind, "hidden") != 0) {
            *out_handoff = handoff;
            return; /* typed display row: synthetic timeline event */
        }
        candidate = cc_strip_context_summary_handoff_message(message);
        if (!candidate) {
            *out_handoff = handoff;
            return;
        }
    } else {
        if (json_obj_get(message, "display_kind")) return; /* display row */
        candidate = json_copy(message);
        if (!candidate) return;
    }

    /* strip internal markers */
    json_obj_del(candidate, CC_COMPRESSED_SUMMARY_METADATA_KEY);
    json_obj_del(candidate, CC_COMPRESSED_SUMMARY_HAS_USER_TURN_KEY);
    json_obj_del(candidate, CC_MICRO_COMPACT_MARKER_KEY);
    json_obj_del(candidate, CC_DB_PERSISTED_MARKER);
    if (is_summary) json_obj_del(candidate, "_row_id");
    json_obj_del(candidate, "display_kind");
    json_obj_del(candidate, "display_metadata");

    /* carry durable display metadata forward */
    json_t *carrier_metadata = json_obj_get(message, "display_metadata");
    if (carrier_metadata && carrier_metadata->type == JSON_OBJECT) {
        json_t *durable = json_object();
        for (size_t k = 0; k < carrier_metadata->c.count; k++) {
            const char *k_key = carrier_metadata->c.keys ? carrier_metadata->c.keys[k] : NULL;
            if (!k_key) continue;
            for (int d = 0; CC_DURABLE_DISPLAY_KEYS[d]; d++) {
                if (strcmp(k_key, CC_DURABLE_DISPLAY_KEYS[d]) == 0) {
                    json_set(durable, k_key,
                             json_copy(carrier_metadata->c.items[k]));
                    break;
                }
            }
        }
        if (json_len(durable) > 0)
            json_set(candidate, "display_metadata", durable);
        else
            json_free(durable);
    }

    json_obj_del(candidate, "api_content");

    if (cc_is_synthetic_compression_user_turn(candidate)) {
        json_free(candidate);
        if (handoff) *out_handoff = handoff;
        return;
    }
    if (!cc_is_actionable_user_turn(candidate)) {
        json_free(candidate);
        if (handoff) *out_handoff = handoff;
        return;
    }

    if (handoff) *out_handoff = handoff;
    *out_live = candidate;
}

/* ── synthetic-row detection + recovery footer ─────────────────────────── */

/* superseded by flow port (PoP credit moved there; wave13 DUP fix) */
 /* True for scaffolding user rows carrying no real user words. */
bool cc_synthetic_user_row(const json_t *content)
{
    if (!content || content->type != JSON_STRING || !content->str_val)
        return true;
    const char *s = content->str_val;
    while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r') s++;
    if (!*s) return true;
    static const char *const prefixes[] = {
        "[System:", "[CONTEXT", "[PRIOR CONTEXT", "[IMPORTANT: Background",
        "[Your active task list", "[Planning state preserved",
        "[ASYNC DELEGATION", "[OUT-OF-BAND", "Cronjob Response:", NULL,
    };
    for (int k = 0; prefixes[k]; k++)
        if (strncmp(s, prefixes[k], strlen(prefixes[k])) == 0) return true;
    return false;
}

#define CC_LEAN_RECOVERY_HEADING "## Context Recovery"

/* PoP: _build_recovery_footer @ agent/context_compressor.py:_build_recovery_footer */
 /* Deterministic pointer to the compacted region in session history.
 * Empty when session_id is empty. malloc'd; caller frees. */
char *cc_build_recovery_footer(const char *session_id, long region_len)
{
    if (!session_id || !*session_id) return strdup("");
    /* Text rebuilt from live Python at edit time. The C was MISSING the role_filter and detail arguments
     * from the session_search call it tells the model to run, so the model would issue a differently
     * scoped search than the reference instructs. It also formatted into a fixed 1024-byte buffer, which
     * truncated silently for a long session id; this sizes the buffer from snprintf instead. */
    static const char *fmt =
        "\n\n## Context Recovery\nThe %ld compacted message(s) remain fully preserved in session history. If you need any detail this summary does not carry (exact command output, file contents, error text, earlier reasoning), recover it with: session_search(query='<keywords>', session_id='%s', role_filter='user,assistant,tool', detail='full') — do not guess at lost specifics when you can look them up.";
    int need = snprintf(NULL, 0, fmt, region_len, session_id);
    if (need < 0) return strdup("");
    char *out = malloc((size_t)need + 1);
    if (!out) return strdup("");
    snprintf(out, (size_t)need + 1, fmt, region_len, session_id);
    return out;
}

/* PoP: _serialize_turns_for_digest @ agent/context_compressor.py:_serialize_turns_for_digest */
 /* "[role] content" lines for digest input; tool rows prefer the pristine
 * snapshot when longer (phase-1 pruning stubs); no-signal rows filtered. */
/* C-ONLY, NO PYTHON COUNTERPART (verified 2026-11-27): there is no _serialize_turns_for_digest and no
 * chunk-digest machinery anywhere in the Python tree. This helper exists only to feed
 * cc_build_chunk_digests, which is itself unbound. It is therefore NOT gate-able for parity: treat its
 * behaviour as a C-side design, and do not read a PORTED verdict on it as evidence. */
char *cc_serialize_turns_for_digest(json_t *turns, json_t *pristine)
{
    if (!turns || turns->type != JSON_ARRAY) return strdup("");
    size_t cap = 256, off = 0;
    char *out = malloc(cap);
    if (!out) return NULL;
    out[0] = '\0';

    for (size_t k = 0; k < turns->c.count; k++) {
        json_t *msg = turns->c.items[k];
        if (!msg || msg->type != JSON_OBJECT) continue;
        const char *role = json_get_str(msg, "role", "");
        const char *content = json_get_str(msg, "content", NULL);
        if (!content || !*content) continue;
        while (*content == ' '||*content=='\t'||*content=='\n') content++;
        if (!*content) continue;

        if (pristine && pristine->type == JSON_OBJECT &&
            strcmp(role ? role : "", "tool") == 0) {
            const char *tcid = json_get_str(msg, "tool_call_id", "");
            char key[64];
            snprintf(key, sizeof(key), "%s", tcid ? tcid : "");
            const char *original = json_get_str(pristine, key, NULL);
            if (original && strlen(original) > strlen(content))
                content = original;
        }
        if (!cc_digest_worthy(role ? role : "", content)) continue;

        size_t need = 4 + strlen(role ? role : "") + 1 + strlen(content) + 2;
        while (off + need > cap) {
            size_t nc = cap * 2;
            char *g = realloc(out, nc);
            if (!g) { free(out); return NULL; }
            out = g; cap = nc;
        }
        off += (size_t)snprintf(out + off, cap - off, "[%s] %s\n\n",
                                role ? role : "", content);
    }
    /* LIVE joins with "\n\n"; strip the single trailing separator */
    while (off >= 2 && out[off-1]=='\n' && out[off-2]=='\n') out[--off]='\0';
    return out;
}

/* ── hygiene timeout + lean demotion stub ──────────────────────────────── */

/* PoP: _is_hygiene_idle_timeout_error @ agent/context_compressor.py:_is_hygiene_idle_timeout_error */
 /* True when the durable cooldown came from a hygiene watchdog timeout
 * (intentional for the pre-agent hygiene pass; must not block the
 * in-conversation compressor). */
bool cc_is_hygiene_idle_timeout_error(const char *error)
{
    if (!error) return false;
    /* casefold + strip ≈ lowercase with whitespace trimmed */
    while (*error == ' ' || *error == '\t' || *error == '\n') error++;
    size_t n = strlen(error);
    char *low = malloc(n + 1);
    if (!low) return false;
    for (size_t k = 0; k < n; k++)
        low[k] = (error[k] >= 'A' && error[k] <= 'Z') ? error[k] + 32 : error[k];
    low[n] = '\0';
    bool hit = strstr(low, "session hygiene compression timed out") != NULL;
    free(low);
    return hit;
}

/* PoP: _lean_recovery_stub @ agent/context_compressor_tail.py:_lean_recovery_stub */
 /* One-line replacement for a demoted tail tool result. malloc'd; caller frees. */
static void cc__thousands(long long v, char *out);   /* defined lower in this file */
char *cc_lean_recovery_stub(const char *tool_name, long content_len,
                            const char *session_id)
{
    /* Rebuilt from live Python (agent/context_compressor_tail.py::_lean_recovery_stub). Two divergences
     * fixed: the recovery hint omitted role_filter='tool' and detail='full' -- and unlike a user row a
     * demoted TOOL result is invisible to the default search, so the hint did not actually recover
     * anything; and the count is formatted with thousands separators, which is what Python's
     * _DEMOTED_STUB_RE expects to read back. Sizing is dynamic: the old 512-byte buffer would truncate a
     * long tool name or session id. */
    const char *tn = (tool_name && *tool_name) ? tool_name : "tool";
    char cnt[40];
    cc__thousands((long long)content_len, cnt);
    char hint[512];
    if (session_id && *session_id)
        snprintf(hint, sizeof(hint),
                 " Recover with session_search(query=..., session_id='%s', "
                 "role_filter='tool', detail='full')", session_id);
    else
        hint[0] = '\0';
    int need = snprintf(NULL, 0, "[%s output demoted at compaction \u2014 %s "
                                 "chars preserved in session history.%s]", tn, cnt, hint);
    if (need < 0) return strdup("");
    char *out = malloc((size_t)need + 1);
    if (!out) return strdup("");
    snprintf(out, (size_t)need + 1, "[%s output demoted at compaction \u2014 %s "
                                    "chars preserved in session history.%s]", tn, cnt, hint);
    return out;
}

/* ── user-turn view projections ────────────────────────────────────────── */

/* PoP: user_originated_turn_view @ agent/context_compressor.py:user_originated_turn_view */
 /* The live human-authored projection of a user row, or NULL. Caller frees. */
json_t *cc_user_originated_turn_view(const json_t *message)
{
    json_t *handoff = NULL, *live = NULL;
    cc_split_user_originated_turn(message, &handoff, &live);
    if (handoff) json_free(handoff);
    return live; /* may be NULL */
}

/* PoP: history_before_user_originated_turn @ agent/context_compressor.py:history_before_user_originated_turn */
 /* Rewind prefix + canonical live view for the row at index. Returns a
 * malloc'd 2-element JSON array [prefix_array, live_view], or NULL with
 * err filled on out-of-range / non-user-originated rows. */
json_t *cc_history_before_user_originated_turn(json_t *messages, long index,
                                               char *err, size_t errsz)
{
    if (!messages || messages->type != JSON_ARRAY ||
        index < 0 || (size_t)index >= json_len(messages)) {
        snprintf(err, errsz, "user turn index is outside the transcript");
        return NULL;
    }
    json_t *selected = json_get(messages, (size_t)index);
    json_t *handoff = NULL, *live = NULL;
    cc_split_user_originated_turn(selected, &handoff, &live);
    if (!live) {
        if (handoff) json_free(handoff);
        snprintf(err, errsz, "selected row is not a user-originated turn");
        return NULL;
    }
    json_t *prefix = json_new_array();
    if (!prefix) { json_free(handoff); json_free(live); return NULL; }
    for (long k = 0; k < index; k++)
        json_append(prefix, json_copy(json_get(messages, (size_t)k)));
    if (handoff)
        json_append(prefix, handoff); /* owns */
    else {
        /* keep array shape consistent even without a scaffold */
    }

    json_t *pair = json_new_array();
    if (!pair) { json_free(prefix); json_free(live); return NULL; }
    json_append(pair, prefix);
    json_append(pair, live);
    return pair;
}

/* ── stale image retirement ────────────────────────────────────────────── */

#define CC_MAX_KEEP_TOOL_IMAGES 3

/* PoP: _retire_stale_tool_result_images @ agent/context_compressor.py:_retire_stale_tool_result_images */
 /* Walks newest-first; keeps the most recent keep_newest image-bearing tool
 * messages intact and retires the rest via cc_strip_images_from_tool_msg.
 * Mutates the array in place; returns the number rewritten. */
long cc_retire_stale_tool_result_images(json_t *result, long keep_newest)
{
    if (!result || result->type != JSON_ARRAY) return 0;
    if (keep_newest < 0) keep_newest = 0;
    long seen = 0, pruned = 0;
    for (size_t ii = result->c.count; ii-- > 0;) {
        json_t *msg = result->c.items[ii];
        if (!msg || msg->type != JSON_OBJECT) continue;
        const char *role = json_get_str(msg, "role", "");
        if (strcmp(role, "tool") != 0) continue;
        if (!cc_tool_content_has_images(json_obj_get(msg, "content"))) continue;
        seen++;
        if (seen <= keep_newest) continue;
        json_t *new_msg = cc_strip_images_from_tool_msg(msg);
        if (!new_msg) continue;
        json_free(result->c.items[ii]);
        result->c.items[ii] = new_msg;
        pruned++;
    }
    return pruned;
}

/* ── verbatim user section (lean tail mode) ────────────────────────────── */

#define CC_LEAN_USER_MESSAGE_MAX_CHARS 4000L
#define CC_LEAN_USER_MESSAGES_BUDGET_CHARS 24000L
#define CC_LEAN_USER_MESSAGES_HEADING "## User Messages (verbatim, newest first)"

extern bool cc_synthetic_user_row(const json_t *content);
extern char *cc_content_text_for_contains(const json_t *content);

/* PoP: _build_verbatim_user_section @ agent/context_compressor.py:_build_verbatim_user_section */
 /* Real user messages embedded verbatim, newest-first under a char budget;
 * straddler truncated rather than dropped. "" when no real user rows.
 * malloc'd; caller frees. */
/* ---- Python agent/compression_marker.py: elide() and the elision marker ----
 * The marker is deliberately verbose and carries ACCURATE omitted/total counts, because it is designed to
 * be non-imitable: a model must never reproduce it in new output. The C previously appended a hardcoded
 * " ...seq[truncated]" with no counts, so every truncated user message in a compacted summary differed
 * from the reference. Lengths below are CODE POINTS (Python len()), not bytes. */
/* Python ELISION_MARKER_MAX_LEN = len(_elision_marker(10**12-1, 10**12-1)) = 115 code points. */
#define CC_ELISION_MARKER_MAX_LEN 115
static int cc__is_cont(unsigned char c) { return (c & 0xC0) == 0x80; }
static long cc__cp_len(const char *s, size_t bytes) {
    long n = 0; for (size_t i = 0; i < bytes; i++) if (!cc__is_cont((unsigned char)s[i])) n++;
    return n;
}
static size_t cc__byte_off(const char *s, size_t bytes, long cp) {
    size_t i = 0; long n = 0;
    while (i < bytes && n < cp) { if (!cc__is_cont((unsigned char)s[i])) n++; i++; }
    return i;
}
static void cc__thousands(long long v, char *out) {
    char tmp[32]; int k = 0; long long a = v < 0 ? -v : v;
    do { tmp[k++] = (char)('0' + (int)(a % 10)); a /= 10; } while (a > 0);
    int w = 0; if (v < 0) out[w++] = '-';
    /* Group by 3 counting from the RIGHT: a comma goes before digit d when d%3==2, except for the
     * leading digit. Counting emitted digits from the left (the first attempt) produced "409,5" instead
     * of "4,095" and "800,0" instead of "8,000". */
    for (int d = k - 1; d >= 0; d--) {
        if (d < k - 1 && d % 3 == 2) out[w++] = ',';
        out[w++] = tmp[d];
    }
    out[w] = '\0';
}
/* U+27EA / U+27EB brackets; template copied from live Python at edit time. */
static char *cc__elision_marker(long long omitted, long long total) {
    char o[40], t[40]; cc__thousands(omitted, o); cc__thousands(total, t);
    const char *pre = "\xE2\x9F\xAA" "SLERMES-CONTEXT-COMPRESSION: ";
    const char *mid = " of ";
    const char *suf = " chars omitted here by Slermes's context compressor." "\xE2\x9F\xAB";
    size_t need = strlen(pre) + strlen(o) + strlen(mid) + strlen(t) + strlen(suf) + 1;
    char *m = malloc(need);
    if (!m) return NULL;
    snprintf(m, need, "%s%s%s%s%s", pre, o, mid, t, suf);
    return m;
}
/* Python elide(): unchanged when it fits; else head (rstripped) + marker with accurate counts, never
 * exceeding `limit` code points -- unless the limit cannot hold the marker, in which case marker alone. */
static char *cc__elide(const char *text, size_t bytes, long limit) {
    long n = cc__cp_len(text, bytes);
    if (n <= limit) { char *c = malloc(bytes + 1); if (!c) return NULL; memcpy(c, text, bytes); c[bytes] = 0; return c; }
    char *mk = cc__elision_marker(n, n);
    if (!mk) return NULL;
    long mlen = cc__cp_len(mk, strlen(mk));
    long head_cp = limit - mlen;
    if (head_cp <= 0) return mk;
    size_t boff = cc__byte_off(text, bytes, head_cp);
    while (boff > 0 && (text[boff-1]==' '||text[boff-1]=='\t'||text[boff-1]=='\n'||text[boff-1]=='\r')) boff--;
    long kept = cc__cp_len(text, boff);
    char *mk2 = cc__elision_marker(n - kept, n);
    free(mk);
    if (!mk2) return NULL;
    size_t sl = strlen(mk2);
    char *out = malloc(boff + sl + 1);
    if (!out) { free(mk2); return NULL; }
    memcpy(out, text, boff); memcpy(out + boff, mk2, sl); out[boff + sl] = 0;
    free(mk2);
    return out;
}

char *cc_build_verbatim_user_section(json_t *turns)
{
    if (!turns || turns->type != JSON_ARRAY) return strdup("");

    size_t cap = 4096, used_len = 0;
    size_t n_collected = 0;
    char **collected = NULL;

    for (size_t ii = turns->c.count; ii-- > 0;) {
        json_t *msg = turns->c.items[ii];
        if (!msg || msg->type != JSON_OBJECT) continue;
        const char *role = json_get_str(msg, "role", "");
        if (strcmp(role, "user") != 0) continue;
        json_t *cj = json_obj_get(msg, "content");
        const char *content = NULL;
        char *projected = NULL;
        if (cj && cj->type == JSON_STRING) {
            content = cj->str_val;
        } else if (cj) {
            projected = cc_content_text_for_contains(cj);
            content = projected;
        }
        if (!content) continue;
        /* Python flattens FIRST and hands _synthetic_user_row the TEXT:
         *     content = _typed_user_text(_content_text_for_contains(msg.get("content")))
         *     if _synthetic_user_row(content): continue
         * This passed the raw content object, but cc_synthetic_user_row returns TRUE for anything that is
         * not a JSON string -- so every parts-list or non-string user body was classified synthetic and
         * silently DROPPED from the verbatim section. Flatten, then test the text. */
        json_t *ctext = json_string(content ? content : "");
        bool synth = cc_synthetic_user_row(ctext);
        if (ctext) json_free(ctext);
        if (synth) { free(projected); continue; }

        /* strip (Python: content.strip()) */
        const char *s = content;
        while (*s==' '||*s=='\t'||*s=='\n'||*s=='\r') s++;
        const char *e = s + strlen(s);
        while (e > s && (e[-1]==' '||e[-1]=='\t'||e[-1]=='\n'||e[-1]=='\r')) e--;
        size_t blen = (size_t)(e - s);

        long remaining = CC_LEAN_USER_MESSAGES_BUDGET_CHARS - (long)used_len;
        if (remaining <= 0) { free(projected); break; }
        /* Python: a marker-only quote would overshoot the budget, so skip the item entirely when the
         * leftover cannot hold the widest elision marker plus content. The C had no such guard and would
         * emit a truncated line that exceeded the budget. */
        long cp_all = cc__cp_len(s, blen);
        if (cp_all > remaining && remaining <= CC_ELISION_MARKER_MAX_LEN) { free(projected); break; }

        long lim = CC_LEAN_USER_MESSAGE_MAX_CHARS < remaining ? CC_LEAN_USER_MESSAGE_MAX_CHARS : remaining;
        char *elided = cc__elide(s, blen, lim);
        if (!elided) { free(projected); break; }
        size_t elen_b = strlen(elided);
        long elen_cp = cc__cp_len(elided, elen_b);

        /* "> " + text with "\n" rendered as "\n> " (Python: text.replace("\n", "\n> ")) */
        size_t nl = 0;
        for (size_t k2 = 0; k2 < elen_b; k2++) if (elided[k2]=='\n') nl++;
        size_t line_cap = 2 + elen_b + nl * 2 + 1;
        char *line = malloc(line_cap);
        if (!line) { free(elided); free(projected); break; }
        size_t off = 0;
        line[off++]='>'; line[off++]=' ';
        for (size_t k2 = 0; k2 < elen_b; k2++) {
            line[off++] = elided[k2];
            if (elided[k2]=='\n') { line[off++]='>'; line[off++]=' '; }
        }
        line[off] = '\0';
        free(elided);

        char **nc = realloc(collected, (n_collected + 1) * sizeof(char *));
        if (!nc) { free(line); free(projected); break; }
        collected = nc;
        collected[n_collected++] = line;
        used_len += (size_t)elen_cp;   /* Python: used += len(text) AFTER elision, in code points */
        free(projected);
    }

    if (n_collected == 0) { free(collected); return strdup(""); }

    size_t total = strlen("\n\n" CC_LEAN_USER_MESSAGES_HEADING "\n") +
                   strlen("\n(Every real user message from the compacted region, quoted "
                          "verbatim. These are the user's actual words and override any "
                          "paraphrase of them above.)") + 4;
    for (size_t k = 0; k < n_collected; k++)
        total += strlen(collected[k]) + 2;

    char *out = malloc(total);
    if (!out) { for (size_t k=0;k<n_collected;k++) free(collected[k]); free(collected); return NULL; }
    strcpy(out, "\n\n" CC_LEAN_USER_MESSAGES_HEADING "\n");
    for (size_t k = 0; k < n_collected; k++) {
        strcat(out, collected[k]);
        if (k + 1 < n_collected) strcat(out, "\n\n");
    }
    strcat(out, "\n(Every real user message from the compacted region, quoted "
                "verbatim. These are the user's actual words and override any "
                "paraphrase of them above.)");

    for (size_t k = 0; k < n_collected; k++) free(collected[k]);
    free(collected);
    return out;
}

/* ── anchor index (mechanical identifier harvest) ──────────────────────── */

#define CC_LEAN_ANCHOR_BUDGET_CHARS 7000
#define CC_LEAN_ANCHOR_HEADING "## Anchor Index (mechanically extracted, exact)"

extern int regex_findall(hregex_t *re, const char *str, char **out, int out_max);

/* PoP: _build_anchor_index @ agent/context_compressor.py:_build_anchor_index */
 /* Regex-harvest exact identifiers; per-category caps; most-frequent first,
 * ties by last-seen order. malloc'd; caller frees. */
char *cc_build_anchor_index(json_t *turns)
{
    if (!turns || turns->type != JSON_ARRAY) return strdup("");

    /* join string contents with 
 */
    size_t cap = 1024, off = 0;
    char *text = malloc(cap);
    if (!text) return NULL;
    text[0] = '\0';
    for (size_t k = 0; k < turns->c.count; k++) {
        json_t *msg = turns->c.items[k];
        if (!msg || msg->type != JSON_OBJECT) continue;
        json_t *cj = json_obj_get(msg, "content");
        if (!cj || cj->type != JSON_STRING || !cj->str_val) continue;
        size_t cl = strlen(cj->str_val);
        while (off + cl + 2 > cap) {
            size_t nc = cap * 2;
            char *g = realloc(text, nc);
            if (!g) { free(text); return NULL; }
            text = g; cap = nc;
        }
        if (off) text[off++] = '\n';
        memcpy(text + off, cj->str_val, cl); off += cl; text[off] = '\0';
    }
    if (!off) { free(text); return strdup(""); }

    static const struct {
        const char *label;
        const char *pattern;   /* POSIX ERE */
        long cap;
    } PATTERNS[] = {
        { "PRs/issues", "#[0-9]{3,6}\\b", 120 },
        { "commits",    "\\b[0-9a-f]{9,40}\\b", 40 },
        /* branches / files / errors were MISSING entirely: the comment below claimed they were "handled
 * below via dedicated scanners", but only handles and urls ever had scanners. Three of Python's seven
 * categories never reached the anchor index, so a compacted region lost its branch names, file paths
 * and exception names -- the exact identifiers this section exists to preserve. POSIX ERE has no \b,
 * so these are boundary-approximate and may match inside a longer token where Python would not. */
        { "branches",   "\\b(fix|feat|docs|refactor|chore|salvage|ent)/[A-Za-z0-9._/-]{3,60}", 40 },
        { "files",      "\\b[[:alnum:]_./-]+/[[:alnum:]._-]+[.](py|ts|tsx|js|rs|md|yaml|yml|json|toml|sh)\\b", 80 },
        { "errors",     "\\b([A-Z][a-zA-Z]*Error|Exception|ENOSPC|EACCES|SIGKILL|Traceback)\\b[^\n]{0,90}", 40 },
        /* errors and urls FIXED after measuring against live Python. Two separate root causes:
         *  - errors was cut at the letter 'n'. POSIX treats backslash as a LITERAL inside a bracket
         *    expression, so [^\n] meant "not the letter n", not "not newline"; the pattern must carry a
         *    real newline byte in the class. Confirmed by instrumenting the loop: the hit arrived as
         *    "ENOSPC " (len 7) straight out of regex_findall, not truncated downstream.
         *  - urls was never implemented at all; the comment claimed a scanner existed. Added, matching
         *    Python's https?://[^\s)"']{10,110} with a cap of 30.
         * Both are covered by tests/test_cc_anchor_index_parity.py as verified sections. */
        { NULL, NULL, 0 },
    };
    /* The remaining LIVE categories (branches/files/errors/handles/urls)
     * need Python-regex shorthands POSIX lacks (\w,  semantics differ);
     * they are handled below via dedicated scanners. */

    size_t total = strlen("\n\n" CC_LEAN_ANCHOR_HEADING "\n") +
                   strlen("\n(Exact identifiers from the compacted region \u2014 use these verbatim, "
                          "and as session_search query anchors to recover their full context.)") + 8;
    size_t used = 0;
    size_t n_sections = 0;
    char **sections = NULL;

    for (int pi = 0; PATTERNS[pi].label; pi++) {
        hregex_t *re = regex_compile(PATTERNS[pi].pattern, 0);
        if (!re) continue;
        char *hits[256];
        int nh = regex_findall(re, text, hits, 256);
        regex_free(re);
        /* count frequencies + last seen (array order == discovery order) */
        typedef struct { char *val; long count; long last; } ent_t;
        ent_t *ents = NULL; size_t n_ents = 0;
        for (int h = 0; h < nh; h++) {
            char *val = hits[h];
            size_t vl = strlen(val);
            /* Python: val = m.group(0).strip().rstrip(".,;:") -- strip() removes ALL six whitespace
             * classes from BOTH ends first. The C ran only the rstrip, so an error line whose captured
             * 90-char tail ended in spaces kept them. */
            while (vl && (val[vl-1]==' '||val[vl-1]=='\t'||val[vl-1]=='\n'||val[vl-1]=='\r'||
                          val[vl-1]=='\v'||val[vl-1]=='\f'))
                val[--vl] = '\0';
            {
                size_t lead = 0;
                while (val[lead]==' '||val[lead]=='\t'||val[lead]=='\n'||val[lead]=='\r'||
                       val[lead]=='\v'||val[lead]=='\f') lead++;
                if (lead) { memmove(val, val + lead, vl - lead + 1); vl -= lead; }
            }
            while (vl && (val[vl-1]=='.'||val[vl-1]==','||val[vl-1]==';'||val[vl-1]==':'))
                val[--vl] = '\0';
            if (vl == 0) continue;
            /* noise filter, CASE-INSENSITIVE: Python tests val.lower() against _ANCHOR_NOISE, so
             * "@Teknium" was dropped there but emitted here. */
            if (strcasecmp(val, "@teknium") == 0 || strcasecmp(val, "@teknium1") == 0)
                continue;
            /* dedupe on the EXACT string: Python keys counts[val], so two case variants are two entries. */
            bool found = false;
            for (size_t e = 0; e < n_ents; e++) {
                if (strcmp(ents[e].val, val) == 0) {
                    ents[e].count++; ents[e].last = h; found = true; break;
                }
            }
            if (!found) {
                ent_t *ne = realloc(ents, (n_ents+1)*sizeof(ent_t));
                if (!ne) break;
                ents = ne;
                ents[n_ents].val = strdup(val);
                ents[n_ents].count = 1;
                ents[n_ents].last = h;
                n_ents++;
            }
        }
        for (int h = 0; h < nh; h++) free(hits[h]);
        if (n_ents == 0) { free(ents); continue; }

        /* rank: most frequent first, ties by last-seen desc; cap */
        for (size_t a = 0; a + 1 < n_ents; a++)
            for (size_t b = 0; b + 1 < n_ents - a; b++) {
                bool swap = ents[b].count < ents[b+1].count ||
                            (ents[b].count == ents[b+1].count &&
                             ents[b].last < ents[b+1].last);
                if (swap) { ent_t tmp = ents[b]; ents[b] = ents[b+1]; ents[b+1] = tmp; }
            }
        long n_rank = n_ents < (size_t)PATTERNS[pi].cap
                      ? (long)n_ents : PATTERNS[pi].cap;

        size_t scap = strlen(PATTERNS[pi].label) + 64 + n_rank * 48;
        char *line = malloc(scap);
        if (!line) { free(ents); break; }
        off = 0;
        off += (size_t)snprintf(line, scap, "%s: ", PATTERNS[pi].label);
        for (long r = 0; r < n_rank && ents[r].val; r++) {
            if (r) { line[off++]=','; line[off++]=' '; }
            off += (size_t)snprintf(line + off, scap - off, "%s", ents[r].val);
            if (ents[r].count > 1)
                off += (size_t)snprintf(line + off, scap - off, "(x%ld)",
                                        ents[r].count);
        }
        line[off] = '\0';
        free(ents);

        if (used + strlen(line) > CC_LEAN_ANCHOR_BUDGET_CHARS) {
            free(line);
            break;
        }
        char **ns = realloc(sections, (n_sections+1)*sizeof(char*));
        if (!ns) { free(line); break; }
        sections = ns;
        sections[n_sections++] = line;
        used += strlen(line);
    }

    /* handles + urls scanners (simple prefix scans, no regex needed) */
    {
        typedef struct { char *val; long count; long last; } ent_t;
        ent_t *h_ents = NULL; size_t n_h = 0;
        const char *p = text;
        long h_seen = 0;   /* match ordinal: Python's enumerate(pattern.finditer(text)) */
        while ((p = strchr(p, '@')) != NULL) {
            const char *s = p + 1;
            const char *e = s;
            while ((*e>='A'&&*e<='Z')||(*e>='a'&&*e<='z')||(*e>='0'&&*e<='9')||*e=='-') e++;
            size_t len = (size_t)(e - s);
            if (len >= 3 && len <= 30) {
                char handle[32];
                snprintf(handle, sizeof(handle), "@%.*s", (int)len, s);
                /* Python applies the noise filter to EVERY category, handles included; this scanner had
                 * none, so the session owner's handle was emitted in every anchor index. */
                if (strcasecmp(handle, "@teknium") == 0 || strcasecmp(handle, "@teknium1") == 0) {
                    h_seen++; p = e; continue;
                }
                bool found=false;
                for (size_t q=0;q<n_h;q++)
                    if (strcmp(h_ents[q].val, handle)==0){h_ents[q].count++;h_ents[q].last=h_seen;found=true;break;}
                if(!found){
                    ent_t *ne=realloc(h_ents,(n_h+1)*sizeof(ent_t));
                    if(ne){h_ents=ne;h_ents[n_h].val=strdup(handle);h_ents[n_h].count=1;h_ents[n_h].last=h_seen;n_h++;}
                }
                h_seen++;
            }
            p = e;
        }
        /* Rank (-count, -last_seen), as the reference does for every category. This scanner emitted
         * insertion order and stored the ENTITY INDEX as `last`, so ties broke on first appearance. */
        for (size_t a = 0; a + 1 < n_h; a++)
            for (size_t b = 0; b + 1 < n_h - a; b++) {
                bool swap = h_ents[b].count < h_ents[b+1].count ||
                            (h_ents[b].count == h_ents[b+1].count && h_ents[b].last < h_ents[b+1].last);
                if (swap) { ent_t tmp = h_ents[b]; h_ents[b] = h_ents[b+1]; h_ents[b+1] = tmp; }
            }
        if (n_h > 0) {
            size_t scap = strlen("handles: ") + n_h * 40 + 16;
            char *line = malloc(scap);
            if (line) {
                size_t o2 = 0;
                o2 += (size_t)snprintf(line, scap, "handles: ");
                long shown = 0;
                for (size_t q = 0; q < n_h && shown < 40; q++, shown++) {
                    if (shown) { line[o2++]=','; line[o2++]=' '; }
                    o2 += (size_t)snprintf(line + o2, scap - o2, "%s", h_ents[q].val);
                    if (h_ents[q].count > 1)
                        o2 += (size_t)snprintf(line + o2, scap - o2, "(x%ld)", h_ents[q].count);
                }
                line[o2]='\0';
                if (used + strlen(line) <= CC_LEAN_ANCHOR_BUDGET_CHARS) {
                    char **ns = realloc(sections, (n_sections+1)*sizeof(char*));
                    if (ns) { sections = ns; sections[n_sections++] = line; used += strlen(line); }
                    else free(line);
                } else free(line);
            }
            for (size_t q=0;q<n_h;q++) free(h_ents[q].val);
            free(h_ents);
        }
    }

    /* urls: Python emits this section (pattern https?://[^\s)"']{10,110}, cap 30). It was NEVER
     * implemented here -- the comment above claimed a scanner existed, so every anchor index silently
     * omitted every URL in the compacted region. */
    {
        typedef struct { char *val; long count; long last; } ent_t;
        ent_t *u_ents = NULL; size_t n_u = 0;
        const char *p2 = text;
        long u_seen = 0;   /* match ordinal for the (-count, -last_seen) ranking */
        while (p2 && *p2) {
            const char *u = strstr(p2, "http");
            if (!u) break;
            const char *scheme_end = NULL;
            if (strncmp(u, "https://", 8) == 0) scheme_end = u + 8;
            else if (strncmp(u, "http://", 7) == 0) scheme_end = u + 7;
            if (!scheme_end) { p2 = u + 1; continue; }
            const char *e2 = scheme_end;
            while (*e2 && !(*e2==' '||*e2=='\t'||*e2=='\n'||*e2=='\r'||*e2==')'||*e2=='"'||*e2=='\'')) e2++;
            size_t body = (size_t)(e2 - scheme_end);
            /* Python's {10,110} is GREEDY-but-bounded: a 200-char url still matches, truncated at 110.
             * The C required body <= 110 and therefore dropped every long url instead of shortening it. */
            if (body >= 10) {
                size_t take = body > 110 ? 110 : body;
                size_t full = (size_t)(scheme_end - u) + take;
                char *val = malloc(full + 1);
                if (val) {
                    memcpy(val, u, full); val[full] = 0;
                    bool found=false;
                    for (size_t q=0;q<n_u;q++)
                        if (strcmp(u_ents[q].val, val)==0){u_ents[q].count++;u_ents[q].last=u_seen;found=true;free(val);break;}
                    if(!found){
                        ent_t *ne=realloc(u_ents,(n_u+1)*sizeof(ent_t));
                        if(ne){u_ents=ne;u_ents[n_u].val=val;u_ents[n_u].count=1;u_ents[n_u].last=u_seen;n_u++;}
                        else free(val);
                    }
                }
                u_seen++;
            }
            p2 = e2 > u ? e2 : u + 1;
        }
        /* (-count, -last_seen) as Python ranks every category: emitting discovery order put the FIRST
         * url ahead of the one that appeared later -- the opposite of the reference's tie-break. */
        for (size_t a = 0; a + 1 < n_u; a++)
            for (size_t b = 0; b + 1 < n_u - a; b++) {
                bool swap = u_ents[b].count < u_ents[b+1].count ||
                            (u_ents[b].count == u_ents[b+1].count && u_ents[b].last < u_ents[b+1].last);
                if (swap) { ent_t tmp = u_ents[b]; u_ents[b] = u_ents[b+1]; u_ents[b+1] = tmp; }
            }
        if (n_u > 0) {
            size_t scap = strlen("urls: ") + 16;
            for (size_t q=0;q<n_u;q++) scap += strlen(u_ents[q].val) + 16;
            char *line = malloc(scap);
            if (line) {
                size_t o3 = 0;
                o3 += (size_t)snprintf(line, scap, "urls: ");
                long shown = 0;
                for (size_t q = 0; q < n_u && shown < 30; q++, shown++) {
                    if (shown) { line[o3++]=','; line[o3++]=' '; }
                    o3 += (size_t)snprintf(line + o3, scap - o3, "%s", u_ents[q].val);
                    if (u_ents[q].count > 1)
                        o3 += (size_t)snprintf(line + o3, scap - o3, "(x%ld)", u_ents[q].count);
                }
                line[o3]='\0';
                if (used + strlen(line) <= CC_LEAN_ANCHOR_BUDGET_CHARS) {
                    char **ns = realloc(sections, (n_sections+1)*sizeof(char*));
                    if (ns) { sections = ns; sections[n_sections++] = line; used += strlen(line); }
                    else free(line);
                } else free(line);
            }
            for (size_t q=0;q<n_u;q++) free(u_ents[q].val);
            free(u_ents);
        }
    }

    free(text);

    if (n_sections == 0) { free(sections); return strdup(""); }
    size_t t2 = strlen("\n\n" CC_LEAN_ANCHOR_HEADING "\n") +
                strlen("\n(Exact identifiers from the compacted region — use these verbatim, "
                       "and as session_search query anchors to recover their full context.)") + 4;
    for (size_t k = 0; k < n_sections; k++) t2 += strlen(sections[k]) + 1;
    char *out = malloc(t2);
    if (!out) { for(size_t k=0;k<n_sections;k++)free(sections[k]); free(sections); return NULL; }
    strcpy(out, "\n\n" CC_LEAN_ANCHOR_HEADING "\n");
    for (size_t k = 0; k < n_sections; k++) {
        strcat(out, sections[k]); strcat(out, "\n");
    }
    strcat(out, "(Exact identifiers from the compacted region — use these verbatim, "
                "and as session_search query anchors to recover their full context.)");
    for (size_t k=0;k<n_sections;k++) free(sections[k]);
    free(sections);
    return out;
}

/* ── _tool_call_id_variants (batch gap) ────────────────────────────────── */

/* PoP: cc_tool_call_id_variants @ agent/context_compressor.py:ContextCompressor._tool_call_id_variants */
 /* Thin forwarder — the policy owner is
 * agent.message_sanitization.tool_call_id_variants (ported as
 * arh_tool_call_id_variants over call_id / id / response_item_id with
 * composite bridge spellings), so the compressor's pairing tolerance can
 * never drift from the pre-call sanitizer's. Fills out[] with malloc'd
 * variant strings; returns the count. */
int cc_tool_call_id_variants(const json_t *tc, char **out, int out_max)
{
    extern int arh_tool_call_id_variants(const json_t *tc, char **out, int out_max);
    return arh_tool_call_id_variants(tc, out, out_max);
}
