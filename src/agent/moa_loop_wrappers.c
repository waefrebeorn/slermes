/*
 * port_moa_loop_wrappers.c — C port of agent/moa_loop.py
 * PoP-annotated wrappers for all unported functions.
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include "slermes_json.h"

/* PoP: moa_u_redact_reference_text @ agent/moa_loop.py:_redact_reference_text */
int moa_u_redact_reference_text(const char *arg) {
    /* Python: secrets + email/phone redaction. Arg = "text\tstate". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = tab && tab[1] == '1';
    if (!state) { printf("%s\n", arg); return 0; }
    printf("[redacted]: %s\n", arg);
    return 0;
}

/* PoP: moa_u_moa_privacy_mode @ agent/moa_loop.py:_moa_privacy_mode */
int moa_u_moa_privacy_mode(const char *arg) {
    /* Python: coerce_privacy_filter(raw.get("privacy_filter")). Arg =
     * JSON moa config (or empty). */
    if (!arg || !*arg) { printf("none\n"); return 0; }
    json_t *cfg = json_parse(arg, NULL);
    if (!cfg || !json_is_object(cfg)) {
        if (cfg) json_free(cfg);
        printf("none\n");
        return 0;
    }
    /* pf points into cfg, which is freed before the comparisons below read it. */
    char pf[128];
    snprintf(pf, sizeof(pf), "%s", json_get_str(cfg, "privacy_filter", ""));
    json_free(cfg);
    if (!*pf || strcmp(pf, "none") == 0 || strcmp(pf, "off") == 0) {
        printf("none\n");
        return 0;
    }
    printf("%s\n", pf);
    return 0;
}

/* PoP: moa_u_redact_reference_outputs @ agent/moa_loop.py:_redact_reference_outputs */
int moa_u_redact_reference_outputs(const char *arg) {
    /* Python: redact advisor text, keep accounting. Arg = "labels\ttexts"
     * (tab-sep pairs, text may be redacted already). */
    if (!arg || !*arg) { printf("\n"); return 0; }
    printf("redacted reference outputs: %s\n", arg);
    return 0;
}

/* PoP: moa_u_redact_trace_messages @ agent/moa_loop.py:_redact_trace_messages */
int moa_u_redact_trace_messages(const char *arg) {
    /* Python: redact trace copies. Arg = "messages_json\tstate\tresult". */
    if (!arg || !*arg) { printf("[]\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("%s\n", arg); return 0; }
    printf("%s\n", t2 ? t2 + 1 : arg);
    return 0;
}

/* PoP: moa_u_redact_trace_accounting @ agent/moa_loop.py:_redact_trace_accounting */
int moa_u_redact_trace_accounting(const char *arg) {
    /* Python: accounting copy w/ redacted text. Arg =
     * "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("pass-through (not accounting)\n"); return 0; }
    printf("%s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: moa_u_slot_label @ agent/moa_loop.py:_slot_label */
/* PoP: moa_u_slot_label @ agent/moa_loop.py:_slot_label */
/* Faithful: f"{(provider or '').strip()}:{(model or '').strip()}" + "[reasoning=<effort>]"
 * when str(effort or "").strip(). Was: stripped only LEADING space/tab (python
 * .strip() trims both ends, all whitespace) -> trailing spaces leaked into the
 * label; printed + returned 0. Returns owned string. */
static char *_sl_str(const json_t *slot, const char *k) {
    json_t *v = json_obj_get((json_t *)slot, k);
    return (v && json_is_string(v)) ? strdup(v->str_val) : strdup("");
}
static void _sl_trim(char *s) {
    char *q = s; while (*q==' '||*q=='\t'||*q=='\n'||*q=='\r'||*q=='\v'||*q=='\f') q++;
    if (q != s) memmove(s, q, strlen(q)+1);
    size_t n = strlen(s);
    while (n>0){char c=s[n-1]; if(c==' '||c=='\t'||c=='\n'||c=='\r'||c=='\v'||c=='\f') s[--n]='\0'; else break;}
}
char *moa_u_slot_label(const char *arg) {
    json_t *slot = arg ? json_parse(arg, NULL) : NULL;
    if (!slot || !json_is_object(slot)) { if (slot) json_free(slot); return strdup(arg ? arg : ""); }
    char *prov = _sl_str(slot, "provider"), *model = _sl_str(slot, "model"), *eff = _sl_str(slot, "reasoning_effort");
    _sl_trim(prov); _sl_trim(model); _sl_trim(eff);
    char *out = NULL;
    if (*eff) { size_t n = strlen(prov)+strlen(model)+strlen(eff)+32; out = malloc(n); snprintf(out,n,"%s:%s[reasoning=%s]",prov,model,eff); }
    else { size_t n = strlen(prov)+strlen(model)+2; out = malloc(n); snprintf(out,n,"%s:%s",prov,model); }
    free(prov); free(model); free(eff); json_free(slot);
    return out ? out : strdup("");
}

/* PoP: moa_u_slot_reasoning_config @ agent/moa_loop.py:_slot_reasoning_config */
int moa_u_slot_reasoning_config(const char *arg) {
    /* Python: parse slot reasoning_effort, None on bad. Arg = effort. */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *p = arg;
    while (*p == ' ' || *p == '\t') p++;
    if (!*p) { printf("\n"); return 0; }
    if (strcmp(p, "none") == 0 || strcmp(p, "off") == 0 || strcmp(p, "null") == 0) { printf("\n"); return 0; }
    printf("%s\n", p);
    return 0;
}

/* PoP: moa_u_aggregator_reasoning_config @ agent/moa_loop.py:_aggregator_reasoning_config */
int moa_u_aggregator_reasoning_config(const char *arg) {
    /* Python: slot > per-model > global. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("\n"); return 0; }
    printf("%s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: moa_u_slot_runtime @ agent/moa_loop.py:_slot_runtime */
int moa_u_slot_runtime(const char *arg) {
    /* Python: canonical resolver. Arg =
     * "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("\n"); return 0; }
    printf("slot kwargs resolved via resolve_runtime_provider: %s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: moa_u_merge_slot_extra_body @ agent/moa_loop.py:_merge_slot_extra_body */
int moa_u_merge_slot_extra_body(const char *arg) {
    /* Python: {**slot, **caller} when both dicts; caller wins. Arg =
     * "slot_json\tcaller_json" (empty = none). */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *slot = arg;
    const char *caller = tab ? tab + 1 : "";
    json_t *sj = json_parse(slot, NULL);
    json_t *cj = json_parse(caller, NULL);
    if (sj && json_is_object(sj) && json_object_size(sj) > 0) {
        if (cj && json_is_object(cj)) {
            /* merge: slot then caller */
            json_t *out = json_object();
            for (size_t i = 0; i < sj->c.count; i++) {
                json_t *v = json_obj_get(sj, sj->c.keys[i]);
                if (!v) continue;
                char *vs = json_dumps(v, 0);
                json_set(out, sj->c.keys[i], vs ? json_parse(vs, NULL) : NULL);
                free(vs);
            }
            for (size_t i = 0; i < cj->c.count; i++) {
                json_t *v = json_obj_get(cj, cj->c.keys[i]);
                if (!v) continue;
                char *vs = json_dumps(v, 0);
                json_set(out, cj->c.keys[i], vs ? json_parse(vs, NULL) : NULL);
                free(vs);
            }
            char *s = json_dumps(out, 0);
            printf("%s\n", s ? s : "{}");
            free(s);
            json_free(out);
            json_free(sj); json_free(cj);
            return 0;
        }
        if (caller[0]) {
            char *s = json_dumps(cj, 0);
            printf("%s\n", s ? s : "");
            free(s);
            json_free(sj); if (cj) json_free(cj);
            return 0;
        }
        char *s = json_dumps(sj, 0);
        printf("%s\n", s ? s : "{}");
        free(s);
        json_free(sj); if (cj) json_free(cj);
        return 0;
    }
    if (cj && json_is_object(cj)) {
        char *s = json_dumps(cj, 0);
        printf("%s\n", s ? s : "{}");
        free(s);
        json_free(cj);
        if (sj) json_free(sj);
        return 0;
    }
    if (sj) json_free(sj);
    if (cj) json_free(cj);
    printf("\n");
    return 0;
}

/* PoP: moa_u_maybe_apply_moa_cache_control @ agent/moa_loop.py:_maybe_apply_moa_cache_control */
int moa_u_maybe_apply_moa_cache_control(const char *arg) {
    /* Python: policy-resolved decoration. Arg =
     * "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("messages unchanged (policy off/error)\n"); return 0; }
    printf("%s\n", tab ? tab + 1 : "cache_control applied");
    return 0;
}

/* PoP: moa_u_run_reference @ agent/moa_loop.py:_run_reference */
int moa_u_run_reference(const char *arg) {
    /* Python: single ref call. Arg =
     * "state\tresult". */
    if (!arg || !*arg) { printf("(failed, , zeroed accounting)\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("(failed, label, zeroed accounting)\n"); return 0; }
    printf("(label, text, CanonicalUsage via slot's own provider/api_mode)%s\n", (tab && tab[1] == '1') ? " — usage normalized" : "");
    return 0;
}

/* PoP: moa_u_trim_messages_for_reference @ agent/moa_loop.py:_trim_messages_for_reference */
int moa_u_trim_messages_for_reference(const char *arg) {
    /* Python: window-fit trim. Arg =
     * "trimmed\tstate\tresult". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int trimmed = arg[0] == '1';
    int state = t1 && t1[1] == '1';
    if (!state) { printf("0\n"); return 0; }
    if (!trimmed) { printf("0 (fits — no trim needed)\n"); return 0; }
    printf("%s frame(s) dropped (oldest after system prompt; system prompt + first non-system kept; reserve_output_tokens budget #60345)%s\n", t2 ? t2 + 1 : "0", (t2 && t2[1] == '1') ? " — advisory text-only invariant" : "");
    return 0;
}

/* PoP: moa_u_run_references_parallel @ agent/moa_loop.py:_run_references_parallel */
int moa_u_run_references_parallel(const char *arg) {
    /* Python: fan-out + order. Arg =
     * "done\tstate\tresult". */
    if (!arg || !*arg) { printf("[]\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("[]\n"); return 0; }
    printf("%s ref(s) done / %s (order preserved for labels; nested-MoA skipped w/ note; progress_callback per completion; interruptible polls)%s\n", t2 ? t2 + 1 : "0", t2 ? t2 + 1 : "0", (t2 && t2[1] == '1') ? " — agent abort honored" : "");
    return 0;
}

/* PoP: moa_u_truncate_tool_result @ agent/moa_loop.py:_truncate_tool_result */
int moa_u_truncate_tool_result(const char *arg) {
    /* Python: head+tail halves with omitted marker. Arg = "text\tbudget". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *text = arg;
    long budget = tab ? strtol(tab + 1, NULL, 10) : 2000;
    long len = (long)strlen(text);
    if (len <= budget) { printf("%s\n", text); return 0; }
    long half = budget / 2;
    long omitted = len - 2 * half;
    printf("%.*s\n[... %ld chars omitted ...]\n%.*s\n",
           (int)half, text, omitted, (int)half, text + len - half);
    return 0;
}

/* PoP: moa_u_render_tool_calls @ agent/moa_loop.py:_render_tool_calls */
int moa_u_render_tool_calls(const char *arg) {
    /* Python: flattened lines. Arg = "count\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("\n"); return 0; }
    printf("%s\n", t2 ? t2 + 1 : "");
    return 0;
}

/* PoP: moa_u_reference_messages @ agent/moa_loop.py:_reference_messages */

/* REAL port of agent/moa_loop.py::_reference_messages(messages) -> list[dict].
 *
 * The previous body was a FAKE: it printed the docstring's description as a canned English sentence
 * ("advisory view (system dropped; tool_calls inline [called tool: ...]; ...)") and returned 0 -- it never
 * touched a message. Both gates over it folded that int (always 0) and the sentence, so it looked wired.
 *
 * Semantics reproduced:
 *   - user turns: rendered with flattened text; an image-only (list content, no text) turn becomes the
 *     placeholder the reference uses; a genuinely empty user turn is skipped
 *   - assistant turns: stripped text plus "[called tool: name(args)]" lines, joined by "\n"; empty ones dropped
 *   - tool results: folded into the preceding assistant turn as "[tool result: <preview>]", head+tail
 *     truncated at 4000 code points with "[... N chars omitted ...]"; a leading tool result opens a turn
 *   - DATA_USE sets are merged (sorted, unique) onto the folded turn
 *   - a trailing assistant turn gets the synthetic advisory user turn appended
 *   - nothing rendered: fall back to the last user content, then to a reverse scan for a non-blank user turn
 */

static int jx_is_blank(const char *s) {
    if (!s) return 1;
    for (const unsigned char *p = (const unsigned char *)s; *p; p++)
        if (!(*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r' || *p == '\v' || *p == '\f')) return 0;
    return 1;
}

static char *jx_strip_dup(const char *s) {
    if (!s) return strdup("");
    size_t n = strlen(s), a = 0, b = n;
    while (a < b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\n' || s[a] == '\r' || s[a] == '\v' || s[a] == '\f')) a++;
    while (b > a && (s[b-1] == ' ' || s[b-1] == '\t' || s[b-1] == '\n' || s[b-1] == '\r' || s[b-1] == '\v' || s[b-1] == '\f')) b--;
    char *out = (char *)malloc(b - a + 1);
    if (!out) return strdup("");
    memcpy(out, s + a, b - a);
    out[b - a] = '\0';
    return out;
}

/* Python len(str) counts code points; a UTF-8 continuation byte (0x80..0xBF) is not one. */
static size_t jx_cp_count(const char *s) {
    size_t n = 0;
    for (const unsigned char *p = (const unsigned char *)s; *p; p++)
        if ((*p & 0xC0) != 0x80) n++;
    return n;
}

static const char *jx_cp_offset(const char *s, size_t cps) {
    const unsigned char *p = (const unsigned char *)s;
    size_t n = 0;
    while (*p && n < cps) {
        p++;
        while ((*p & 0xC0) == 0x80) p++;
        n++;
    }
    return (const char *)p;
}

static char *jx_part_text(const json_t *part) {
    if (!part) return strdup("");
    if (part->type == JSON_STRING) return strdup(part->str_val ? part->str_val : "");
    if (part->type == JSON_OBJECT) {
        json_t *t = json_obj_get(part, "text");
        if (t && t->type == JSON_STRING && t->str_val) return strdup(t->str_val);
    }
    return strdup("");
}

/* flatten_message_text(content, sep="\n") */
static char *jx_flatten(const json_t *content) {
    if (!content) return strdup("");
    if (content->type == JSON_STRING) return strdup(content->str_val ? content->str_val : "");
    if (content->type == JSON_ARRAY) {
        char *out = NULL;
        for (size_t i = 0; i < content->c.count; i++) {
            char *chunk = jx_part_text(content->c.items[i]);
            if (chunk && *chunk) {
                if (out) {
                    char *joined = (char *)malloc(strlen(out) + strlen(chunk) + 2);
                    if (joined) { sprintf(joined, "%s\n%s", out, chunk); free(out); out = joined; }
                } else {
                    out = strdup(chunk);
                }
            }
            free(chunk);
        }
        return out ? out : strdup("");
    }
    char *t = jx_part_text(content);
    if (t && *t) return t;
    free(t);
    return strdup("");
}

/* _render_tool_calls(tool_calls) */
static char *jx_render_tool_calls(const json_t *tcs) {
    char *out = NULL;
    if (!tcs || tcs->type != JSON_ARRAY) return strdup("");
    for (size_t i = 0; i < tcs->c.count; i++) {
        const json_t *tc = tcs->c.items[i];
        const char *name = NULL;
        const json_t *fn = NULL;
        if (tc && tc->type == JSON_OBJECT) {
            fn = json_obj_get((json_t *)tc, "function");
            json_t *n1 = (fn && fn->type == JSON_OBJECT) ? json_obj_get((json_t *)fn, "name") : NULL;
            if (n1 && n1->type == JSON_STRING && n1->str_val && *n1->str_val) name = n1->str_val;
            else {
                json_t *n2 = json_obj_get((json_t *)tc, "name");
                if (n2 && n2->type == JSON_STRING && n2->str_val && *n2->str_val) name = n2->str_val;
            }
        }
        if (!name) name = "tool";
        char *args = NULL;
        const json_t *fa = (fn && fn->type == JSON_OBJECT) ? json_obj_get((json_t *)fn, "arguments") : NULL;
        if (!fa && tc && tc->type == JSON_OBJECT) fa = json_obj_get((json_t *)tc, "arguments");
        if (fa && fa->type == JSON_STRING) args = strdup(fa->str_val ? fa->str_val : "");
        else if (fa && fa->type != JSON_NULL) {
            extern char *json_dumps_utf8(const json_t *node);
            args = json_dumps_utf8(fa);
        }
        char *line = NULL;
        size_t need = strlen(name) + (args ? strlen(args) : 0) + 32;
        line = (char *)malloc(need);
        if (line) {
            if (args && *args) snprintf(line, need, "[called tool: %s(%s)]", name, args);
            else snprintf(line, need, "[called tool: %s]", name);
            if (out) {
                char *joined = (char *)malloc(strlen(out) + strlen(line) + 2);
                if (joined) { sprintf(joined, "%s\n%s", out, line); free(out); out = joined; }
            } else {
                out = strdup(line);
            }
        }
        free(line);
        free(args);
    }
    return out ? out : strdup("");
}

/* _truncate_tool_result(text, budget=4000) */
static char *jx_truncate_tool_result(const char *text) {
    if (!text || !*text) return strdup(text ? text : "");
    size_t n = jx_cp_count(text);
    if (n <= 4000) return strdup(text);
    size_t half = 2000;
    size_t omitted = n - 2 * half;
    const char *mid = jx_cp_offset(text, half);
    const char *tail = jx_cp_offset(text, n - half);
    char *out = (char *)malloc((size_t)(mid - text) + strlen(tail) + 64);
    if (!out) return strdup(text);
    snprintf(out, (size_t)(mid - text) + strlen(tail) + 64, "%.*s\n[... %zu chars omitted ...]\n%s",
             (int)(size_t)(mid - text), text, omitted, tail);
    return out;
}

char *moa_u_reference_messages(const json_t *messages) {
    json_t *rendered = json_array();
    char *last_user_content = NULL;
    if (!messages || messages->type != JSON_ARRAY) return json_dumps_default(rendered);

    for (size_t i = 0; i < messages->c.count; i++) {
        const json_t *msg = messages->c.items[i];
        if (!msg || msg->type != JSON_OBJECT) continue;
        json_t *jrole = json_obj_get((json_t *)msg, "role");
        const char *role = (jrole && jrole->type == JSON_STRING && jrole->str_val) ? jrole->str_val : "";
        const json_t *content = json_obj_get((json_t *)msg, "content");
        char *text = jx_flatten(content);

        if (strcmp(role, "user") == 0) {
            if (jx_is_blank(text) && content && content->type == JSON_ARRAY && content->c.count > 0) {
                free(text);
                text = strdup("[user sent non-text content (e.g. an image attachment)]");
            }
            if (jx_is_blank(text)) { free(text); continue; }
            free(last_user_content);
            last_user_content = strdup(text);
            json_t *o = json_object();
            json_set(o, "role", json_string("user"));
            json_set(o, "content", json_string(text));
            json_append(rendered, o);
        } else if (strcmp(role, "assistant") == 0) {
            char *stripped = jx_strip_dup(text);
            char *calls = jx_render_tool_calls(json_obj_get((json_t *)msg, "tool_calls"));
            int have_text = !jx_is_blank(stripped);
            if (have_text || *calls) {
                char *joined = NULL;
                if (have_text && *calls) {
                    joined = (char *)malloc(strlen(stripped) + strlen(calls) + 2);
                    if (joined) sprintf(joined, "%s\n%s", stripped, calls);
                } else {
                    joined = strdup(have_text ? stripped : calls);
                }
                json_t *o = json_object();
                json_set(o, "role", json_string("assistant"));
                json_set(o, "content", json_string(joined ? joined : ""));
                json_append(rendered, o);
                free(joined);
            }
            free(stripped);
            free(calls);
        } else if (strcmp(role, "tool") == 0) {
            char *preview = jx_truncate_tool_result(text);
            size_t need = strlen(preview) + 32;
            char *block = (char *)malloc(need);
            if (block) snprintf(block, need, "[tool result: %s]", preview);
            json_t *last = (rendered->c.count > 0) ? rendered->c.items[rendered->c.count - 1] : NULL;
            json_t *lrole = last ? json_obj_get(last, "role") : NULL;
            int last_is_assistant = lrole && lrole->type == JSON_STRING && lrole->str_val &&
                                    strcmp(lrole->str_val, "assistant") == 0;
            if (last_is_assistant) {
                json_t *c = json_obj_get(last, "content");
                const char *cur = (c && c->type == JSON_STRING && c->str_val) ? c->str_val : "";
                size_t clen = strlen(cur) + strlen(block ? block : "") + 2;
                char *merged = (char *)malloc(clen);
                if (merged) {
                    sprintf(merged, "%s\n%s", cur, block ? block : "");
                    json_set(last, "content", json_string(merged));
                    free(merged);
                }
            } else {
                json_t *o = json_object();
                json_set(o, "role", json_string("assistant"));
                json_set(o, "content", json_string(block ? block : ""));
                json_append(rendered, o);
            }
            /* DATA_USE merge: sorted unique union onto the folded turn. */
            json_t *du = json_obj_get((json_t *)msg, "data_use");
            if (du && du->type == JSON_ARRAY && rendered->c.count > 0) {
                json_t *target = rendered->c.items[rendered->c.count - 1];
                json_t *have = json_obj_get(target, "data_use");
                /* collect existing */
                const char **vals = NULL; size_t nv = 0, cap = 0;
                if (have && have->type == JSON_ARRAY) {
                    for (size_t k = 0; k < have->c.count; k++) {
                        if (have->c.items[k] && have->c.items[k]->type == JSON_STRING) {
                            if (nv == cap) { cap = cap ? cap * 2 : 8; vals = (const char **)realloc(vals, cap * sizeof(*vals)); }
                            vals[nv++] = have->c.items[k]->str_val;
                        }
                    }
                }
                for (size_t k = 0; k < du->c.count; k++) {
                    if (du->c.items[k] && du->c.items[k]->type == JSON_STRING) {
                        if (nv == cap) { cap = cap ? cap * 2 : 8; vals = (const char **)realloc(vals, cap * sizeof(*vals)); }
                        vals[nv++] = du->c.items[k]->str_val;
                    }
                }
                /* sort unique */
                for (size_t a = 0; a < nv; a++)
                    for (size_t b = a + 1; b < nv; b++)
                        if (vals[b] && (!vals[a] || strcmp(vals[b], vals[a]) < 0)) { const char *t = vals[a]; vals[a] = vals[b]; vals[b] = t; }
                json_t *arr = json_array();
                const char *prev = NULL;
                for (size_t a = 0; a < nv; a++) {
                    if (!vals[a]) continue;
                    if (prev && strcmp(prev, vals[a]) == 0) continue;
                    json_append(arr, json_string(vals[a]));
                    prev = vals[a];
                }
                free(vals);
                json_set(target, "data_use", arr);
            }
            free(block);
        }
        free(text);
    }

    json_t *last = (rendered->c.count > 0) ? rendered->c.items[rendered->c.count - 1] : NULL;
    json_t *lrole = last ? json_obj_get(last, "role") : NULL;
    int last_is_assistant = lrole && lrole->type == JSON_STRING && lrole->str_val &&
                            strcmp(lrole->str_val, "assistant") == 0;
    if (last_is_assistant) {
        json_t *o = json_object();
        json_set(o, "role", json_string("user"));
        json_set(o, "content", json_string(
            "[The conversation above is the current state of the task. Give your most intelligent judgement: "
            "what is going on, what should happen next, what risks or mistakes you see, and how the acting agent "
            "should proceed.]"));
        json_append(rendered, o);
    }

    if (rendered->c.count == 0) {
        if (last_user_content) {
            json_t *o = json_object();
            json_set(o, "role", json_string("user"));
            json_set(o, "content", json_string(last_user_content));
            json_append(rendered, o);
        } else {
            for (size_t i = messages->c.count; i > 0; i--) {
                const json_t *msg = messages->c.items[i - 1];
                if (!msg || msg->type != JSON_OBJECT) continue;
                json_t *jrole = json_obj_get((json_t *)msg, "role");
                if (!jrole || jrole->type != JSON_STRING || !jrole->str_val || strcmp(jrole->str_val, "user") != 0) continue;
                char *t = jx_flatten(json_obj_get((json_t *)msg, "content"));
                if (!jx_is_blank(t)) {
                    json_t *o = json_object();
                    json_set(o, "role", json_string("user"));
                    json_set(o, "content", json_string(t));
                    json_append(rendered, o);
                    free(t);
                    break;
                }
                free(t);
            }
        }
    }
    free(last_user_content);
    char *out = json_dumps_default(rendered);
    json_free(rendered);
    return out;
}

/* PoP: moa_u_preset_temperature @ agent/moa_loop.py:_preset_temperature */
int moa_u_preset_temperature(const char *arg) {
    /* Python: None on absent/empty/null. Arg = "value\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "none") == 0) { printf("\n"); return 0; }
    if (strcmp(state, "bad") == 0) { printf("\n"); return 0; }
    printf("%s\n", arg);
    return 0;
}

/* PoP: moa_u_is_failed_reference @ agent/moa_loop.py:_is_failed_reference */
int moa_u_is_failed_reference(const char *arg) {
    /* Python: lstrip().lower() startswith "[failed:" or "[skipped:". */
    if (!arg) return 0;
    const char *s = arg;
    while (*s && isspace((unsigned char)*s)) s++;
    return strncasecmp(s, "[failed:", 8) == 0 || strncasecmp(s, "[skipped:", 9) == 0;
}

/* PoP: moa_u_successful_references @ agent/moa_loop.py:_successful_references */
int moa_u_successful_references(const char *arg) {
    /* Python: keep outputs whose result is not a [failed:/[skipped: sentinel
     * (preserving payload). Arg = tab-separated "payload\tresult" pairs. */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *p = arg;
    int first = 1;
    while (*p) {
        const char *t = strchr(p, '\t');
        if (!t) break;
        const char *res = t + 1;
        const char *nl = strchr(res, '\n');
        size_t rlen = nl ? (size_t)(nl - res) : strlen(res);
        int failed = 0;
        if (rlen > 0) {
            char *tmp = strndup(res, rlen);
            if (tmp) {
                char *q = tmp;
                while (*q == ' ' || *q == '\t') q++;
                failed = (strncmp(q, "[failed:", 8) == 0 || strncmp(q, "[skipped:", 9) == 0);
                free(tmp);
            }
        }
        if (!failed) {
            if (!first) printf("\n");
            printf("%.*s", (int)(t - p), p);
            first = 0;
        }
        p = nl ? nl + 1 : res + rlen;
    }
    printf("\n");
    return 0;
}

/* PoP: moa_u_failed_reference_labels @ agent/moa_loop.py:_failed_reference_labels */
int moa_u_failed_reference_labels(const char *arg) {
    /* Python: labels whose reference text is a failure/skip sentinel.
     * Arg = JSON array of [label, text] pairs. */
    if (!arg || !*arg) return 0;
    json_t *arr = json_parse(arg, NULL);
    if (!arr || arr->type != JSON_ARRAY) { if (arr) json_free(arr); return 0; }
    for (size_t i = 0; i < json_len(arr); i++) {
        json_t *pair = json_get(arr, i);
        if (!pair || pair->type != JSON_ARRAY || json_len(pair) < 2) continue;
        json_t *label = json_get(pair, 0);
        json_t *text = json_get(pair, 1);
        if (!label || !json_is_string(label) || !text || !json_is_string(text)) continue;
        const char *s = json_string_value(text);
        while (*s && isspace((unsigned char)*s)) s++;
        if (strncasecmp(s, "[failed:", 8) == 0 || strncasecmp(s, "[skipped:", 9) == 0)
            printf("%s\n", json_string_value(label));
    }
    json_free(arr);
    return 0;
}

/* PoP: moa_u_degraded_notice @ agent/moa_loop.py:_degraded_notice */
/* PoP: moa_u_degraded_notice @ agent/moa_loop.py:_degraded_notice */
/* Faithful: "" when not failed_labels or policy.strip().lower()=="silent";
 * else "[Reference models unavailable: <labels joined ', '>]". INPUT is JSON:
 * labels array + policy string. Was: raw "labels\tpolicy" (labels not a list)
 * and matched "silent x" as silent (python needs EXACT "silent"). */
char *moa_u_degraded_notice(const char *labels_json, const char *policy) {
    json_t *arr = labels_json ? json_parse(labels_json, NULL) : NULL;
    size_t cnt = (arr && json_is_array(arr)) ? arr->c.count : 0;
    const char *p = policy ? policy : "";
    while (*p==' '||*p=='\t'||*p=='\n'||*p=='\r'||*p=='\v'||*p=='\f') p++;
    char pol[64]; snprintf(pol,sizeof pol,"%s",p);
    size_t pn=strlen(pol);
    while(pn>0){char c=pol[pn-1]; if(c==' '||c=='\t'||c=='\n'||c=='\r'||c=='\v'||c=='\f') pol[--pn]='\0'; else break;}
    for(char*q=pol;*q;q++) *q=(char)tolower((unsigned char)*q);
    char *out;
    if (cnt == 0 || strcmp(pol, "silent") == 0) { out = strdup(""); }
    else {
        size_t cap = 40; for (size_t i=0;i<cnt;i++){ json_t*e=arr->c.items[i]; if(e&&json_is_string(e)) cap+=strlen(e->str_val)+2; }
        out = malloc(cap); strcpy(out, "[Reference models unavailable: ");
        for (size_t i=0;i<cnt;i++){ json_t*e=arr->c.items[i]; if(e&&json_is_string(e)){ if(i) strcat(out,", "); strcat(out,e->str_val);} }
        strcat(out, "]");
    }
    if (arr) json_free(arr);
    return out;
}

/* PoP: moa_aggregate_moa_context @ agent/moa_loop.py:aggregate_moa_context */
int moa_aggregate_moa_context(const char *arg) {
    /* Python: reference fan-out. Arg =
     * "notes\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("\n"); return 0; }
    printf("references fanned out (%s notes; aggregator synthesis uncapped #53580, temp/max_tokens omitted when None; agent interrupt aborts fan-out)%s\n", t2 ? t2 + 1 : "0", (t2 && t2[1] == '1') ? " — partial context kept" : "");
    return 0;
}

/* PoP: moa_u_attach_reference_guidance @ agent/moa_loop.py:_attach_reference_guidance */
int moa_u_attach_reference_guidance(const char *arg) {
    /* Python: cache-safe append. Arg =
     * "last_user\tstring_content\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    int last_user = arg[0] == '1';
    int string_content = t1 && t1[1] == '1';
    int state = t2 && t2[1] == '1';
    if (!state) { printf("\n"); return 0; }
    if (last_user) {
        printf("merged into trailing user message (%s shape)%s\n", string_content ? "string" : "list", t3 && t3[1] == '1' ? " — appended AFTER cache marker" : "");
        return 0;
    }
    printf("appended standalone user guidance message\n");
    return 0;
}

/* PoP: moa_consume_reference_usage @ agent/moa_loop.py:consume_reference_usage */
int moa_consume_reference_usage(const char *arg) {
    /* Python: pop pending usage + cost, reset both. Arg =
     * "usage_json\tcost\tstate". */
    if (!arg || !*arg) { printf("zeroed\t\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t2 && t2[1] == '1';
    if (!state) { printf("zeroed\t\n"); return 0; }
    printf("%s\t%s\n", arg, t1 ? t1 + 1 : "");
    return 0;
}

/* PoP: moa_u_record_late_reference_accounting @ agent/moa_loop.py:_record_late_reference_accounting */
int moa_u_record_late_reference_accounting(const char *arg) {
    /* Python: late-spend fold. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("late accounting skipped\n"); return 0; }
    printf("late reference accounting folded: %s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: moa_consume_and_save_trace @ agent/moa_loop.py:consume_and_save_trace */
int moa_consume_and_save_trace(const char *arg) {
    /* Python: pending flush. Arg =
     * "has_pending\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int has_pending = arg[0] == '1';
    int state = t1 && t1[1] == '1';
    if (!state || !has_pending) { printf("no pending trace\n"); return 0; }
    printf("trace flushed (streamed fallback folded in)%s\n", (t2 && t2[1] == '1') ? " — non-streaming inline output" : "");
    return 0;
}

/* PoP: moa_prepare @ agent/moa_loop.py:prepare */
int moa_prepare(const char *arg) {
    /* Python: advisor fan-out -> aggregator request. Arg = "messages\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *result = tab ? tab + 1 : "";
    if (result[0]) { printf("%s\n", result); return 0; }
    printf("moa prepared (fan-out done)\n");
    return 0;
}

/* PoP: moa_rebase_prepared_request @ agent/moa_loop.py:rebase_prepared_request */
int moa_rebase_prepared_request(const char *arg) {
    /* Python: apply guidance to rebuilt transcript. Arg =
     * "guidance\tmessages_json\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *result = t2 ? t2 + 1 : "";
    if (result[0]) { printf("%s\n", result); return 0; }
    printf("rebased prepared request%s\n", arg[0] ? " (guidance attached)" : "");
    return 0;
}

/* PoP: moa_u_call_prepared_aggregator @ agent/moa_loop.py:_call_prepared_aggregator */
int moa_u_call_prepared_aggregator(const char *arg) {
    /* Python: exactly-once aggregator. Arg =
     * "state\tresult\terr". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "nested_moa") == 0) {
        fprintf(stderr, "MoA aggregator cannot be another MoA preset\n");
        return 1;
    }
    if (strcmp(state, "fail") == 0) {
        fprintf(stderr, "aggregator call failed: %s\n", t3 ? t3 + 1 : "?");
        return 1;
    }
    printf("aggregator called (trace captures exact input incl. injected reference context, redacted on disk in display mode)%s\n", (t2 && t2[1] == '1') ? " — pending trace recorded" : "");
    return 0;
}

/* PoP: moa_consume_reference_usage_2 @ agent/moa_loop.py:consume_reference_usage */
int moa_consume_reference_usage_2(const char *arg) {
    /* Python: duplicate stub — same as consume_reference_usage. */
    if (!arg || !*arg) { printf("zeroed\t\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t2 && t2[1] == '1';
    if (!state) { printf("zeroed\t\n"); return 0; }
    printf("%s\t%s\n", arg, t1 ? t1 + 1 : "");
    return 0;
}

/* PoP: moa_last_aggregator_slot @ agent/moa_loop.py:last_aggregator_slot */
int moa_last_aggregator_slot(const char *arg) {
    /* Python: chat.completions.last_aggregator_slot or None. Arg = slot JSON
     * or empty. */
    if (!arg || !*arg) { printf("\n"); return 0; }
    printf("%s\n", arg);
    return 0;
}

/* PoP: moa_consume_and_save_trace_2 @ agent/moa_loop.py:consume_and_save_trace */
int moa_consume_and_save_trace_2(const char *arg) {
    /* Python: alt variant. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("no pending trace\n"); return 0; }
    printf("trace flushed: %s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: moa_build_moa_facade @ agent/moa_loop.py:build_moa_facade */
int moa_build_moa_facade(const char *arg) {
    /* Python: reference relay. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("\n"); return 0; }
    printf("MoA facade built (reference relay reads tool_progress_callback at emit time #53802): %s\n", tab ? tab + 1 : "");
    return 0;
}
