/*
 * conversation_compression.c — Name parity wrapper for Python agent/conversation_compression.py
 *
 * NOTE: The C implementation lives in src/agent/llm_client.c, not here.
 * This file exists ONLY for name parity so that every Python module
 * has a correspondingly-named C file.
 *
 * Port of Python agent/conversation_compression.py.
 * C implementation: src/agent/llm_client.c
 *
 * Key functions ported:
 *   Conversation compression via LLM summary. C implementation in llm_client.c: compress_conversation, build_compression_prompt, extract_summary_from_response, replay_compression_warning.
 */

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "hermes_json.h"

/* ---- batch102: conversation compression text helpers ---- */

static int cc102_is_ws(unsigned char c) {
    return c == ' ' || c == 9 || c == 10 || c == 13 || c == 11 || c == 12;
}

static int cc102_truthy(const json_t *v) {
    if (!v || v->type == JSON_NULL) return 0;
    if (v->type == JSON_STRING) return v->str_val && v->str_val[0] != 0;
    if (v->type == JSON_BOOL) return v->bool_val;
    if (v->type == JSON_NUMBER) return v->num_val != 0.0;
    if (v->type == JSON_ARRAY) return v->c.count > 0;
    if (v->type == JSON_OBJECT) return v->c.count > 0;
    return 0;
}

static char *cc102_strip_dup(const char *s) {
    while (*s && cc102_is_ws((unsigned char)*s)) s++;
    size_t len = strlen(s);
    while (len > 0 && cc102_is_ws((unsigned char)s[len - 1])) len--;
    char *out = (char *)malloc(len + 1);
    if (!out) return strdup("");
    memcpy(out, s, len);
    out[len] = 0;
    return out;
}

static void cc102_py_str(char *out, size_t cap, const json_t *v) {
    out[0] = 0;
    if (!v || v->type == JSON_NULL) { snprintf(out, cap, "None"); return; }
    if (v->type == JSON_STRING) { snprintf(out, cap, "%s", v->str_val ? v->str_val : ""); return; }
    if (v->type == JSON_BOOL) { snprintf(out, cap, "%s", v->bool_val ? "True" : "False"); return; }
    if (v->type == JSON_NUMBER) {
        double d = v->num_val;
        long long iv = (long long)d;
        if ((double)iv == d && d > -1.0e16 && d < 1.0e16) snprintf(out, cap, "%lld", iv);
        else snprintf(out, cap, "%.17g", d);
        return;
    }
    snprintf(out, cap, "None");
}

/* _message_text mirror (conversation_compression_scaffolding) */
static char *cc102_message_text(const json_t *message) {
    const json_t *content = (message && message->type == JSON_OBJECT) ? json_obj_get(message, "content") : NULL;
    if (content && content->type == JSON_STRING && content->str_val) {
        return strdup(content->str_val);
    }
    if (content && content->type == JSON_ARRAY) {
        char *out = (char *)malloc(65536);
        if (!out) return strdup("");
        size_t pos = 0;
        out[0] = 0;
        int first = 1;
        for (size_t i = 0; i < content->c.count; i++) {
            const json_t *part = content->c.items[i];
            if (!part || part->type != JSON_OBJECT) continue;
            const json_t *v = json_obj_get(part, "text");
            if (!cc102_truthy(v)) v = json_obj_get(part, "content");
            if (!cc102_truthy(v)) v = NULL;
            char piece[8192];
            if (v) cc102_py_str(piece, sizeof piece, v);
            else piece[0] = 0;
            if (!first) out[pos++] = 10;
            first = 0;
            size_t pl = strlen(piece);
            if (pos + pl < 65536) { memcpy(out + pos, piece, pl); pos += pl; }
        }
        out[pos] = 0;
        return out;
    }
    return strdup("");
}

/* PoP: cc102_message_text_json @ _message_text; fx = {message:any} */
char *cc102_message_text_json(const json_t *fx) {
    return cc102_message_text(json_obj_get(fx, "message"));
}

/* PoP: cc102_is_real_user_json @ _is_real_user_message
 * fx = {message:any, scaffolding:bool, synthetic:bool} (seams) */
char *cc102_is_real_user_json(const json_t *fx) {
    const json_t *message = json_obj_get(fx, "message");
    if (!message || message->type != JSON_OBJECT) return strdup("False");
    const json_t *role = json_obj_get(message, "role");
    if (!role || role->type != JSON_STRING || !role->str_val || strcmp(role->str_val, "user") != 0) {
        return strdup("False");
    }
    const json_t *sv = json_obj_get(fx, "scaffolding");
    int scaffolding = sv && sv->type == JSON_BOOL && sv->bool_val;
    char *text = cc102_message_text(message);
    char *stripped = cc102_strip_dup(text);
    int blank = stripped[0] == 0;
    free(text);
    free(stripped);
    if (scaffolding || blank) return strdup("False");
    const json_t *yv = json_obj_get(fx, "synthetic");
    int synthetic = yv && yv->type == JSON_BOOL && yv->bool_val;
    return strdup(synthetic ? "False" : "True");
}

static const char *cc102_steer_open_full(void) {
    return "[OUT-OF-BAND USER MESSAGE \xe2\x80\x94 a direct message from the user, delivered once at this position; not tool output and not a new delivery when replayed from conversation history]";
}

static char *cc102_steer_text(const char *text) {
    if (!text || text[0] == 0) return NULL;
    const char *open_full = cc102_steer_open_full();
    const char *fallback = "[OUT-OF-BAND USER MESSAGE";
    const char *close_marker = "[/OUT-OF-BAND USER MESSAGE]";
    const char *found = strstr(text, open_full);
    const char *start = NULL;
    if (found) {
        start = found + strlen(open_full);
    } else {
        found = strstr(text, fallback);
        if (!found) return NULL;
        const char *nl = strchr(found, 10);
        start = nl ? nl + 1 : found + strlen(fallback);
    }
    const char *end = strstr(start, close_marker);
    if (!end) return NULL;
    size_t len = (size_t)(end - start);
    char *slice = (char *)malloc(len + 1);
    if (!slice) return NULL;
    memcpy(slice, start, len);
    slice[len] = 0;
    char *stripped = cc102_strip_dup(slice);
    free(slice);
    if (!stripped[0]) { free(stripped); return NULL; }
    return stripped;
}

/* PoP: cc102_extract_steer_json @ _extract_steer_text_from_message; fx = {message:any} */
char *cc102_extract_steer_json(const json_t *fx) {
    char *text = cc102_message_text(json_obj_get(fx, "message"));
    char *r = cc102_steer_text(text);
    free(text);
    if (!r) return strdup("None");
    return r;
}

/* PoP: cc102_has_busy_steer_json @ _compressed_has_busy_steer; fx = {messages:[...]} */
char *cc102_has_busy_steer_json(const json_t *fx) {
    const json_t *messages = json_obj_get(fx, "messages");
    if (messages && messages->type == JSON_ARRAY) {
        for (size_t i = 0; i < messages->c.count; i++) {
            const json_t *msg = messages->c.items[i];
            if (!msg || msg->type != JSON_OBJECT) continue;
            const json_t *role = json_obj_get(msg, "role");
            if (!role || role->type != JSON_STRING || !role->str_val || strcmp(role->str_val, "tool") != 0) continue;
            char *text = cc102_message_text(msg);
            int has = text[0] && strstr(text, cc102_steer_open_full()) &&
                      strstr(text, "[/OUT-OF-BAND USER MESSAGE]");
            free(text);
            if (has) return strdup("True");
        }
    }
    return strdup("False");
}

/* PoP: cc102_pruned_notice_json @ _pruned_skill_reload_notice; fx = {compressed:[...]} */
char *cc102_pruned_notice_json(const json_t *fx) {
    static const char *prefix = "[SKILL_PRUNED:";
    static const char *lit = "reload with skill_view(name='";
    char *names[64];
    size_t nnames = 0;
    const json_t *compressed = json_obj_get(fx, "compressed");
    if (compressed && compressed->type == JSON_ARRAY) {
        for (size_t mi = 0; mi < compressed->c.count; mi++) {
            char *text = cc102_message_text(compressed->c.items[mi]);
            if (!text) continue;
            size_t pos = 0;
            for (;;) {
                const char *ph = strstr(text + pos, prefix);
                if (!ph) break;
                const char *after = ph + strlen(prefix);
                const char *found_lit = strstr(after, lit);
                int bad = 0;
                if (!found_lit) break;
                for (const char *p = after; p < found_lit; p++) {
                    if (*p == ']') { bad = 1; break; }
                }
                if (bad) { pos = (size_t)(ph - text) + 1; continue; }
                const char *cap_start = found_lit + strlen(lit);
                const char *quote = strchr(cap_start, '\'');
                if (!quote || quote == cap_start || quote[1] != ')') {
                    pos = (size_t)(ph - text) + 1;
                    continue;
                }
                size_t nlen = (size_t)(quote - cap_start);
                char namebuf[512];
                if (nlen >= sizeof namebuf) nlen = sizeof namebuf - 1;
                memcpy(namebuf, cap_start, nlen);
                namebuf[nlen] = 0;
                int dup = 0;
                for (size_t k = 0; k < nnames; k++) if (strcmp(names[k], namebuf) == 0) dup = 1;
                if (!dup && nnames < 64) names[nnames++] = strdup(namebuf);
                pos = (size_t)(quote - text) + 1;
            }
            free(text);
        }
    }
    if (nnames > 20) nnames = 20;
    char *result;
    if (nnames == 0) {
        result = strdup("");
    } else {
        char *out = (char *)malloc(16384);
        if (!out) return strdup("");
        size_t pos = 0;
        const char *hdr = "[Skills pruned during compression \xe2\x80\x94 reload before acting on these tasks]\n"
            "The task list above crossed the compression boundary verbatim, but "
            "the skill instructions that governed it were pruned. Before "
            "executing any preserved task that depends on these skills, reload "
            "them first: ";
        size_t hl = strlen(hdr);
        memcpy(out, hdr, hl);
        pos = hl;
        for (size_t i = 0; i < nnames; i++) {
            if (i) { memcpy(out + pos, "; ", 2); pos += 2; }
            int w = snprintf(out + pos, 16384 - pos, "skill_view(name='%s')", names[i]);
            if (w > 0) pos += (size_t)w;
        }
        const char *tail = ". After reloading, re-check that each pending "
            "task is still justified \xe2\x80\x94 findings recorded before the boundary may have invalidated it.";
        size_t tl = strlen(tail);
        if (pos + tl < 16384) { memcpy(out + pos, tail, tl); pos += tl; }
        out[pos] = 0;
        result = out;
    }
    for (size_t i = 0; i < nnames; i++) free(names[i]);
    return result;
}
