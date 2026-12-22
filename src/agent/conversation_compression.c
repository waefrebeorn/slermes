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
#include "slermes_json.h"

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

/* ---- batch103: anchor merge/insert/ensure ---- */

static void cc103_escape(char *out, size_t cap, size_t *pos, const char *s) {
    size_t p = *pos;
    if (p + 1 < cap) out[p++] = '"';
    size_t i = 0;
    while (s && s[i]) {
        unsigned char c = (unsigned char)s[i];
        if (c < 0x80) {
            char tmp[16];
            const char *rep = NULL;
            char one[2];
            one[0] = (char)c; one[1] = 0;
            if (c == '"') rep = "\\\"";
            else if (c == 92) rep = "\\\\";
            else if (c == 10) rep = "\\n";
            else if (c == 13) rep = "\\r";
            else if (c == 9) rep = "\\t";
            else if (c == 8) rep = "\\b";
            else if (c == 12) rep = "\\f";
            else if (c < 0x20) { snprintf(tmp, sizeof tmp, "\\u%04x", c); rep = tmp; }
            else rep = one;
            size_t rl = strlen(rep);
            if (p + rl < cap) { memcpy(out + p, rep, rl); p += rl; }
            i++;
        } else {
            unsigned long cp = c;
            size_t clen = 1;
            if (c >= 0xC2 && c <= 0xDF && s[i + 1]) { cp = ((c & 0x1F) << 6) | ((unsigned char)s[i + 1] & 0x3F); clen = 2; }
            else if (c >= 0xE0 && c <= 0xEF && s[i + 1] && s[i + 2]) { cp = ((c & 0x0F) << 12) | (((unsigned char)s[i + 1] & 0x3F) << 6) | ((unsigned char)s[i + 2] & 0x3F); clen = 3; }
            else if (c >= 0xF0 && c <= 0xF4 && s[i + 1] && s[i + 2] && s[i + 3]) { cp = ((c & 0x07) << 18) | (((unsigned char)s[i + 1] & 0x3F) << 12) | (((unsigned char)s[i + 2] & 0x3F) << 6) | ((unsigned char)s[i + 3] & 0x3F); clen = 4; }
            char tmp[32];
            if (cp > 0xFFFF) {
                unsigned long hi = 0xD800 + ((cp - 0x10000) >> 10);
                unsigned long lo = 0xDC00 + ((cp - 0x10000) & 0x3FF);
                snprintf(tmp, sizeof tmp, "\\u%04x\\u%04x", (unsigned)hi, (unsigned)lo);
            } else {
                snprintf(tmp, sizeof tmp, "\\u%04x", (unsigned)cp);
            }
            size_t tl = strlen(tmp);
            if (p + tl < cap) { memcpy(out + p, tmp, tl); p += tl; }
            i += clen;
        }
    }
    if (p + 1 < cap) out[p++] = '"';
    out[p] = 0;
    *pos = p;
}

static int cc103_keycmp(const void *a, const void *b) {
    const char * const *ka = (const char * const *)a;
    const char * const *kb = (const char * const *)b;
    return strcmp(*ka, *kb);
}

static void cc103_render_sorted(char *out, size_t cap, size_t *pos, const json_t *v) {
    size_t p = *pos;
    if (!v || v->type == JSON_NULL) {
        if (p + 4 < cap) { memcpy(out + p, "null", 4); p += 4; }
    } else if (v->type == JSON_BOOL) {
        const char *t = v->bool_val ? "true" : "false";
        size_t tl = strlen(t);
        if (p + tl < cap) { memcpy(out + p, t, tl); p += tl; }
    } else if (v->type == JSON_STRING) {
        cc103_escape(out, cap, &p, v->str_val ? v->str_val : "");
    } else if (v->type == JSON_NUMBER) {
        char nb[64];
        double d = v->num_val;
        long long iv = (long long)d;
        if ((double)iv == d && d > -1.0e16 && d < 1.0e16) snprintf(nb, sizeof nb, "%lld", iv);
        else {
            int done = 0;
            for (int prec = 15; prec <= 17 && !done; prec++) {
                snprintf(nb, sizeof nb, "%.*g", prec, d);
                if (strtod(nb, NULL) == d) done = 1;
            }
            if (!done) snprintf(nb, sizeof nb, "%.17g", d);
            if (!strchr(nb, '.') && !strchr(nb, 'e') && !strchr(nb, 'E')) {
                size_t len = strlen(nb);
                if (len + 2 < sizeof nb) { nb[len] = '.'; nb[len + 1] = '0'; nb[len + 2] = 0; }
            }
        }
        size_t nl = strlen(nb);
        if (p + nl < cap) { memcpy(out + p, nb, nl); p += nl; }
    } else if (v->type == JSON_ARRAY) {
        if (p + 1 < cap) out[p++] = '[';
        for (size_t i = 0; i < v->c.count; i++) {
            if (i) { if (p + 2 < cap) { out[p++] = ','; out[p++] = ' '; } }
            cc103_render_sorted(out, cap, &p, v->c.items[i]);
        }
        if (p + 1 < cap) out[p++] = ']';
    } else if (v->type == JSON_OBJECT) {
        if (p + 1 < cap) out[p++] = '{';
        const char **keys = (const char **)calloc(v->c.count ? v->c.count : 1, sizeof(char *));
        size_t nk = 0;
        if (keys) {
            for (size_t i = 0; i < v->c.count; i++) {
                int dup = 0;
                for (size_t k = 0; k < nk; k++) if (strcmp(keys[k], v->c.keys[i]) == 0) { dup = 1; break; }
                if (!dup) keys[nk++] = v->c.keys[i];
            }
            qsort(keys, nk, sizeof(char *), cc103_keycmp);
        }
        for (size_t k = 0; k < nk; k++) {
            if (k) { if (p + 2 < cap) { out[p++] = ','; out[p++] = ' '; } }
            cc103_escape(out, cap, &p, keys[k]);
            if (p + 2 < cap) { out[p++] = ':'; out[p++] = ' '; }
            cc103_render_sorted(out, cap, &p, json_obj_get(v, keys[k]));
        }
        free(keys);
        if (p + 1 < cap) out[p++] = '}';
    }
    out[p] = 0;
    *pos = p;
}

static void cc103_remove_key(json_t *obj, const char *key) {
    if (!obj || obj->type != JSON_OBJECT) return;
    for (size_t i = 0; i < obj->c.count; i++) {
        if (strcmp(obj->c.keys[i], key) == 0) {
            obj->c.count--;
            if (i < obj->c.count) {
                obj->c.keys[i] = obj->c.keys[obj->c.count];
                obj->c.items[i] = obj->c.items[obj->c.count];
            }
            return;
        }
    }
}

/* drop_stale_api_content seam (fixtures without ordered replay sidecars):
 * pops api_content + codex_message_items */
static void cc103_drop_stale(json_t *msg) {
    cc103_remove_key(msg, "api_content");
    cc103_remove_key(msg, "codex_message_items");
}

static void cc103_replace_content(json_t *message, json_t *content) {
    json_set(message, "content", content);
    cc103_drop_stale(message);
}

/* PoP: cc103_replace_content_json @ _replace_message_content
 * fx = {message:{...}, content:any} -> sorted json of message */
char *cc103_replace_content_json(const json_t *fx) {
    json_t *message = json_copy(json_obj_get(fx, "message"));
    cc103_replace_content(message, json_copy(json_obj_get(fx, "content")));
    char *out = (char *)malloc(65536);
    if (!out) return strdup("{}");
    size_t pos = 0;
    out[0] = 0;
    cc103_render_sorted(out, 65536, &pos, message);
    json_free(message);
    return out;
}

static void cc103_py_str(char *out, size_t cap, const json_t *v) {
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

static int cc103_truthy(const json_t *v) {
    if (!v || v->type == JSON_NULL) return 0;
    if (v->type == JSON_STRING) return v->str_val && v->str_val[0] != 0;
    if (v->type == JSON_BOOL) return v->bool_val;
    if (v->type == JSON_NUMBER) return v->num_val != 0.0;
    if (v->type == JSON_ARRAY) return v->c.count > 0;
    if (v->type == JSON_OBJECT) return v->c.count > 0;
    return 0;
}

static void cc103_merge_anchor(json_t *target, json_t *anchor) {
    const json_t *anchor_content = json_obj_get(anchor, "content");
    const json_t *target_content = json_obj_get(target, "content");
    int a_list = anchor_content && anchor_content->type == JSON_ARRAY;
    int t_list = target_content && target_content->type == JSON_ARRAY;
    if (a_list || t_list) {
        json_t *merged = json_array();
        const json_t *srcs[2];
        srcs[0] = anchor_content;
        srcs[1] = target_content;
        for (int s = 0; s < 2; s++) {
            if (srcs[s] && srcs[s]->type == JSON_ARRAY) {
                for (size_t i = 0; i < srcs[s]->c.count; i++) json_append(merged, json_copy(srcs[s]->c.items[i]));
            } else {
                char buf[8192];
                if (cc103_truthy(srcs[s])) cc103_py_str(buf, sizeof buf, srcs[s]);
                else buf[0] = 0;
                json_t *part = json_object();
                json_set(part, "type", json_string("text"));
                json_set(part, "text", json_string(buf));
                json_append(merged, part);
            }
        }
        cc103_replace_content(target, merged);
    } else {
        char abuf[8192], tbuf[8192];
        if (cc103_truthy(anchor_content)) cc103_py_str(abuf, sizeof abuf, anchor_content);
        else abuf[0] = 0;
        if (cc103_truthy(target_content)) cc103_py_str(tbuf, sizeof tbuf, target_content);
        else tbuf[0] = 0;
        char joined[16384];
        snprintf(joined, sizeof joined, "%s\n\n%s", abuf, tbuf);
        char *stripped = cc102_strip_dup(joined);
        cc103_replace_content(target, json_string(stripped));
        free(stripped);
    }
    static const char *const flags[] = {
        "_todo_snapshot_synthetic", "_empty_recovery_synthetic", "_verification_stop_synthetic",
        "_pre_verify_synthetic", "_dropped_toolcall_nudge", NULL};
    for (int i = 0; flags[i]; i++) cc103_remove_key(target, flags[i]);
    /* record_absorbed_message seam: no-op */
}

/* PoP: cc103_merge_anchor_json @ _merge_anchor_into_user_message
 * fx = {target:{...}, anchor:{...}} -> sorted json of target */
char *cc103_merge_anchor_json(const json_t *fx) {
    json_t *target = json_copy(json_obj_get(fx, "target"));
    json_t *anchor = json_copy(json_obj_get(fx, "anchor"));
    cc103_merge_anchor(target, anchor);
    char *out = (char *)malloc(65536);
    if (!out) return strdup("{}");
    size_t pos = 0;
    out[0] = 0;
    cc103_render_sorted(out, 65536, &pos, target);
    json_free(target);
    json_free(anchor);
    return out;
}

static const char *cc103_role_of(const json_t *m) {
    if (!m || m->type != JSON_OBJECT) return NULL;
    const json_t *r = json_obj_get(m, "role");
    return (r && r->type == JSON_STRING) ? r->str_val : NULL;
}

/* insert anchor into messages (owned copy); returns outcome string literal */
static const char *cc103_insert_anchor(json_t *messages, json_t *anchor, int summary_content) {
    /* preferred: first assistant not preceded by user */
    if (messages && messages->type == JSON_ARRAY) {
        for (size_t i = 0; i < messages->c.count; i++) {
            const char *r = cc103_role_of(messages->c.items[i]);
            if (r && strcmp(r, "assistant") == 0) {
                const char *pr = i > 0 ? cc103_role_of(messages->c.items[i - 1]) : NULL;
                if (i == 0 || !pr || strcmp(pr, "user") != 0) {
                    json_set(anchor, "_db_persisted", json_bool(1));
                    /* insert at i */
                    json_t *nm = json_array();
                    for (size_t k = 0; k < messages->c.count; k++) {
                        if (k == i) json_append(nm, anchor);
                        json_append(nm, messages->c.items[k]);
                    }
                    free(messages->c.keys);
                    free(messages->c.items);
                    messages->c.keys = nm->c.keys;
                    messages->c.items = nm->c.items;
                    messages->c.count = nm->c.count;
                    free(nm);
                    return "inserted";
                }
            }
        }
        const char *last_role = messages->c.count > 0 ? cc103_role_of(messages->c.items[messages->c.count - 1]) : NULL;
        if (messages->c.count == 0 || !last_role || strcmp(last_role, "user") != 0 || summary_content) {
            json_set(anchor, "_db_persisted", json_bool(1));
            json_append(messages, anchor);
            return "inserted";
        }
        json_t *last = messages->c.items[messages->c.count - 1];
        cc103_merge_anchor(last, anchor);
        json_set(last, "_db_persisted", json_bool(1));
        return "merged";
    }
    return "inserted";
}

/* PoP: cc103_insert_anchor_json @ _insert_real_user_anchor
 * fx = {messages:[...], anchor:{...}, summary_content:bool}
 * -> "<outcome>|<sorted json messages>" */
char *cc103_insert_anchor_json(const json_t *fx) {
    json_t *messages = json_copy(json_obj_get(fx, "messages"));
    json_t *anchor = json_copy(json_obj_get(fx, "anchor"));
    const json_t *sv = json_obj_get(fx, "summary_content");
    int summary_content = sv && sv->type == JSON_BOOL && sv->bool_val;
    const char *outcome = cc103_insert_anchor(messages, anchor, summary_content);
    char *rendered = (char *)malloc(65536);
    if (!rendered) return strdup("");
    size_t pos = 0;
    rendered[0] = 0;
    cc103_render_sorted(rendered, 65536, &pos, messages);
    char *out = (char *)malloc(strlen(rendered) + 32);
    if (!out) { free(rendered); return strdup(""); }
    sprintf(out, "%s|%s", outcome, rendered);
    free(rendered);
    json_free(messages);
    return out;
}

/* PoP: cc103_ensure_user_turn_json @ _ensure_compressed_has_user_turn
 * fx = {original:[...], compressed:[...], busy:bool, inflight:bool,
 *       summary_content:bool, continuation_outcome:str}
 * (is_real_user_message seam: per-message "_real" marker field)
 * -> outcome string only */
char *cc103_ensure_user_turn_json(const json_t *fx) {
    json_t *original = json_copy(json_obj_get(fx, "original"));
    json_t *compressed = json_copy(json_obj_get(fx, "compressed"));
    const json_t *bv = json_obj_get(fx, "busy");
    int busy = bv && bv->type == JSON_BOOL && bv->bool_val;
    const json_t *iv = json_obj_get(fx, "inflight");
    int inflight = iv && iv->type == JSON_BOOL && iv->bool_val;
    const char *result = NULL;
    char *outcome_buf = NULL;
    int has_real = 0;
    if (compressed && compressed->type == JSON_ARRAY) {
        for (size_t i = 0; i < compressed->c.count; i++) {
            const json_t *m = compressed->c.items[i];
            if (m && m->type == JSON_OBJECT && cc103_truthy(json_obj_get(m, "_real"))) has_real = 1;
        }
    }
    if (has_real || busy) {
        result = "already_present";
    } else if (inflight && compressed && compressed->type == JSON_ARRAY && compressed->c.count > 0) {
        result = "already_present";
    } else {
        const json_t *sv = json_obj_get(fx, "summary_content");
        int summary_content = sv && sv->type == JSON_BOOL && sv->bool_val;
        if (original && original->type == JSON_ARRAY) {
            for (long i = (long)original->c.count - 1; i >= 0 && !result; i--) {
                json_t *message = original->c.items[i];
                if (message && message->type == JSON_OBJECT && cc103_truthy(json_obj_get(message, "_real"))) {
                    json_t *anchor_copy = json_copy(message);
                    result = cc103_insert_anchor(compressed, anchor_copy, summary_content);
                    break;
                }
                if (!message || message->type != JSON_OBJECT) continue;
                const char *r = cc103_role_of(message);
                if (!r || strcmp(r, "tool") != 0) continue;
                char *text = cc102_message_text(message);
                char *steer = cc102_steer_text(text);
                free(text);
                if (steer) {
                    json_t *anchor = json_object();
                    json_set(anchor, "role", json_string("user"));
                    json_set(anchor, "content", json_string(steer));
                    free(steer);
                    result = cc103_insert_anchor(compressed, anchor, summary_content);
                    break;
                }
            }
        }
        if (!result) {
            const json_t *cv = json_obj_get(fx, "continuation_outcome");
            outcome_buf = strdup((cv && cv->type == JSON_STRING && cv->str_val) ? cv->str_val : "");
            result = outcome_buf;
        }
    }
    char *out = strdup(result ? result : "");
    free(outcome_buf);
    json_free(original);
    json_free(compressed);
    return out;
}

/* ---- batch104: scoped identity helpers ---- */

static int cc104_truthy(const json_t *v) {
    if (!v || v->type == JSON_NULL) return 0;
    if (v->type == JSON_STRING) return v->str_val && v->str_val[0] != 0;
    if (v->type == JSON_BOOL) return v->bool_val;
    if (v->type == JSON_NUMBER) return v->num_val != 0.0;
    if (v->type == JSON_ARRAY) return v->c.count > 0;
    if (v->type == JSON_OBJECT) return v->c.count > 0;
    return 0;
}

static int cc104_json_equal(const json_t *a, const json_t *b) {
    int an = !a || a->type == JSON_NULL;
    int bn = !b || b->type == JSON_NULL;
    if (an || bn) return an && bn;
    if (a->type == JSON_STRING && b->type == JSON_STRING) {
        return strcmp(a->str_val ? a->str_val : "", b->str_val ? b->str_val : "") == 0;
    }
    if (a->type == JSON_NUMBER && b->type == JSON_NUMBER) return a->num_val == b->num_val;
    if (a->type == JSON_BOOL && b->type == JSON_BOOL) return a->bool_val == b->bool_val;
    if (a->type != b->type) return 0;
    if (a->type == JSON_ARRAY) {
        if (a->c.count != b->c.count) return 0;
        for (size_t i = 0; i < a->c.count; i++) {
            if (!cc104_json_equal(a->c.items[i], b->c.items[i])) return 0;
        }
        return 1;
    }
    if (a->type == JSON_OBJECT) {
        if (a->c.count != b->c.count) return 0;
        for (size_t i = 0; i < a->c.count; i++) {
            const json_t *bv = json_obj_get(b, a->c.keys[i]);
            if (!bv || !cc104_json_equal(a->c.items[i], bv)) return 0;
        }
        return 1;
    }
    return 0;
}

static int cc104_messages_match(const json_t *left, const json_t *right) {
    if (!left || left->type != JSON_OBJECT || !right || right->type != JSON_OBJECT) return 0;
    if (!cc104_json_equal(json_obj_get(left, "role"), json_obj_get(right, "role"))) return 0;
    if (!cc104_json_equal(json_obj_get(left, "content"), json_obj_get(right, "content"))) return 0;
    const json_t *lt = json_obj_get(left, "timestamp");
    const json_t *rt = json_obj_get(right, "timestamp");
    int lnull = !lt || lt->type == JSON_NULL;
    int rnull = !rt || rt->type == JSON_NULL;
    if (!lnull && !rnull) return cc104_json_equal(lt, rt);
    return 1;
}

/* PoP: cc104_match_scoped_json @ _messages_match_scoped_identity
 * fx = {left:any, right:any} */
char *cc104_match_scoped_json(const json_t *fx) {
    return strdup(cc104_messages_match(json_obj_get(fx, "left"), json_obj_get(fx, "right")) ? "True" : "False");
}

/* PoP: cc104_strip_marker_json @ _strip_marker_for_comparison
 * fx = {msgs:any} -> sorted json (non-list passes through) */
char *cc104_strip_marker_json(const json_t *fx) {
    const json_t *msgs = json_obj_get(fx, "msgs");
    char *out = (char *)malloc(65536);
    if (!out) return strdup("null");
    size_t pos = 0;
    out[0] = 0;
    if (!msgs || msgs->type != JSON_ARRAY) {
        cc103_render_sorted(out, 65536, &pos, msgs);
        return out;
    }
    json_t *copy = json_array();
    for (size_t i = 0; i < msgs->c.count; i++) {
        const json_t *m = msgs->c.items[i];
        if (m && m->type == JSON_OBJECT) {
            json_t *cm = json_object();
            for (size_t k = 0; k < m->c.count; k++) {
                if (strcmp(m->c.keys[k], "_db_persisted") == 0) continue;
                json_set(cm, m->c.keys[k], json_copy(m->c.items[k]));
            }
            json_append(copy, cm);
        } else {
            json_append(copy, json_copy(m));
        }
    }
    cc103_render_sorted(out, 65536, &pos, copy);
    json_free(copy);
    return out;
}

/* PoP: cc104_stamp_twins_json @ _stamp_scoped_twins
 * fx = {targets:[...], source:{...}, exact_counts_stamped:bool}
 * -> sorted json of targets after stamping */
char *cc104_stamp_twins_json(const json_t *fx) {
    json_t *targets = json_copy(json_obj_get(fx, "targets"));
    json_t *source = json_copy(json_obj_get(fx, "source"));
    const json_t *ev = json_obj_get(fx, "exact_counts_stamped");
    int exact_counts = ev && ev->type == JSON_BOOL && ev->bool_val;
    const json_t *source_ts = source ? json_obj_get(source, "timestamp") : NULL;
    int have_ts = source_ts && source_ts->type != JSON_NULL;
    int exact_hit = 0;
    if (targets && targets->type == JSON_ARRAY) {
        if (have_ts) {
            for (size_t i = 0; i < targets->c.count; i++) {
                json_t *target = targets->c.items[i];
                if (!target || target->type != JSON_OBJECT) continue;
                if (!cc104_json_equal(json_obj_get(target, "timestamp"), source_ts)) continue;
                if (!cc104_messages_match(target, source)) continue;
                if (cc104_truthy(json_obj_get(target, "_db_persisted"))) {
                    if (exact_counts) exact_hit = 1;
                    continue;
                }
                json_set(target, "_db_persisted", json_bool(1));
                exact_hit = 1;
            }
            if (!exact_hit) {
                for (size_t i = 0; i < targets->c.count; i++) {
                    json_t *target = targets->c.items[i];
                    if (!target || target->type != JSON_OBJECT) continue;
                    if (cc104_truthy(json_obj_get(target, "_db_persisted"))) continue;
                    if (cc104_messages_match(target, source)) {
                        json_set(target, "_db_persisted", json_bool(1));
                    }
                }
            }
        } else {
            for (size_t i = 0; i < targets->c.count; i++) {
                json_t *target = targets->c.items[i];
                if (!target || target->type != JSON_OBJECT) continue;
                if (cc104_truthy(json_obj_get(target, "_db_persisted"))) continue;
                if (cc104_messages_match(target, source)) {
                    json_set(target, "_db_persisted", json_bool(1));
                }
            }
        }
    }
    char *out = (char *)malloc(65536);
    if (!out) return strdup("[]");
    size_t pos = 0;
    out[0] = 0;
    cc103_render_sorted(out, 65536, &pos, targets);
    json_free(targets);
    json_free(source);
    return out;
}

/* ---- batch105: todo snapshot strip + direct messages ---- */

static int cc105_is_ws(unsigned char c) {
    return c == ' ' || c == 9 || c == 10 || c == 13 || c == 11 || c == 12;
}

static int cc105_truthy(const json_t *v) {
    if (!v || v->type == JSON_NULL) return 0;
    if (v->type == JSON_STRING) return v->str_val && v->str_val[0] != 0;
    if (v->type == JSON_BOOL) return v->bool_val;
    if (v->type == JSON_NUMBER) return v->num_val != 0.0;
    if (v->type == JSON_ARRAY) return v->c.count > 0;
    if (v->type == JSON_OBJECT) return v->c.count > 0;
    return 0;
}

static char *cc105_rstrip_dup(const char *s, size_t len) {
    while (len > 0 && cc105_is_ws((unsigned char)s[len - 1])) len--;
    char *out = (char *)malloc(len + 1);
    if (!out) return strdup("");
    memcpy(out, s, len);
    out[len] = 0;
    return out;
}

static char *cc105_join_kept(const char *head_in, size_t head_len, const char *tail) {
    /* removesuffix "\n\n" on head; removeprefix "\n\n" on tail */
    if (head_len >= 2 && head_in[head_len - 2] == 10 && head_in[head_len - 1] == 10) head_len -= 2;
    if (tail[0] == 10 && tail[1] == 10) tail += 2;
    size_t tail_len = strlen(tail);
    if (head_len > 0 && tail_len > 0) {
        char *out = (char *)malloc(head_len + 2 + tail_len + 1);
        if (!out) return strdup("");
        memcpy(out, head_in, head_len);
        out[head_len] = 10;
        out[head_len + 1] = 10;
        memcpy(out + head_len + 2, tail, tail_len + 1);
        return out;
    }
    if (head_len > 0) {
        char *out = (char *)malloc(head_len + 1);
        if (!out) return strdup("");
        memcpy(out, head_in, head_len);
        out[head_len] = 0;
        return out;
    }
    return strdup(tail);
}

/* _strip_snapshot_text mirror; returns malloc'd */
static char *cc105_strip_snapshot_text(const char *text) {
    static const char *HEADER = "[Your active task list was preserved across context compression]";
    static const char *FOOTER = "[End of preserved task list]";
    const char *found = strstr(text, HEADER);
    if (!found) return strdup(text);
    size_t start = (size_t)(found - text);
    /* footer-line search from start: line consists solely of FOOTER */
    const char *cursor = text + start;
    const char *footer_end = NULL;
    size_t flen = strlen(FOOTER);
    while (cursor && *cursor) {
        const char *hit = strstr(cursor, FOOTER);
        if (!hit) break;
        int line_start = (hit == text) || (hit > text && hit[-1] == 10);
        const char *after = hit + flen;
        int line_end = (*after == 0) || (*after == 10);
        if (line_start && line_end) { footer_end = after; break; }
        cursor = hit + 1;
    }
    if (!footer_end) {
        return cc105_rstrip_dup(text, start);
    }
    return cc105_join_kept(text, start, footer_end);
}

static void cc105_py_str(char *out, size_t cap, const json_t *v) {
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

/* PoP: cc105_strip_stale_todo_json @ _strip_stale_todo_snapshot; fx = {content:any} */
char *cc105_strip_stale_todo_json(const json_t *fx) {
    static const char *HEADER = "[Your active task list was preserved across context compression]";
    const json_t *content = json_obj_get(fx, "content");
    char *out = (char *)malloc(65536);
    if (!out) return strdup("null");
    size_t pos = 0;
    out[0] = 0;
    if (content && content->type == JSON_STRING && content->str_val) {
        char *stripped = cc105_strip_snapshot_text(content->str_val);
        json_t *sv = json_string(stripped);
        free(stripped);
        cc103_render_sorted(out, 65536, &pos, sv);
        json_free(sv);
        return out;
    }
    if (content && content->type == JSON_ARRAY) {
        json_t *cleaned = json_array();
        for (size_t i = 0; i < content->c.count; i++) {
            const json_t *part = content->c.items[i];
            char textbuf[16384];
            textbuf[0] = 0;
            if (part && part->type == JSON_OBJECT) {
                const json_t *pt = json_obj_get(part, "type");
                if (pt && pt->type == JSON_STRING && pt->str_val && strcmp(pt->str_val, "text") == 0) {
                    const json_t *tv = json_obj_get(part, "text");
                    if (cc105_truthy(tv)) cc105_py_str(textbuf, sizeof textbuf, tv);
                }
            }
            if (!strstr(textbuf, HEADER)) {
                json_append(cleaned, json_copy(part));
            } else {
                char *stripped = cc105_strip_snapshot_text(textbuf);
                if (stripped[0]) {
                    json_t *np = json_copy(part);
                    json_set(np, "text", json_string(stripped));
                    json_append(cleaned, np);
                }
                free(stripped);
            }
        }
        cc103_render_sorted(out, 65536, &pos, cleaned);
        json_free(cleaned);
        return out;
    }
    cc103_render_sorted(out, 65536, &pos, content);
    return out;
}

/* PoP: cc105_todo_only_json @ _todo_snapshot_is_only_content
 * fx = {content:any, stripped:any} */
char *cc105_todo_only_json(const json_t *fx) {
    const json_t *content = json_obj_get(fx, "content");
    const json_t *stripped = json_obj_get(fx, "stripped");
    int r = 0;
    if (content && content->type == JSON_STRING && stripped && stripped->type == JSON_STRING) {
        const char *s = stripped->str_val ? stripped->str_val : "";
        while (*s && cc105_is_ws((unsigned char)*s)) s++;
        r = (*s == 0);
    } else if (content && content->type == JSON_ARRAY && stripped && stripped->type == JSON_ARRAY) {
        r = stripped->c.count == 0;
    }
    return strdup(r ? "True" : "False");
}

/* PoP: cc105_direct_messages_json @ _direct_messages_for_pre_compress_memory
 * fx = {messages:any} -> sorted json list */
char *cc105_direct_messages_json(const json_t *fx) {
    const json_t *messages = json_obj_get(fx, "messages");
    json_t *out_list = json_array();
    if (messages && messages->type == JSON_ARRAY) {
        for (size_t i = 0; i < messages->c.count; i++) {
            const json_t *message = messages->c.items[i];
            if (!message || message->type != JSON_OBJECT) continue;
            const json_t *role = json_obj_get(message, "role");
            const char *rs = (role && role->type == JSON_STRING) ? role->str_val : NULL;
            if (!rs || (strcmp(rs, "user") != 0 && strcmp(rs, "assistant") != 0)) continue;
            if (cc105_truthy(json_obj_get(message, "_compressed_summary"))) continue;
            if (strcmp(rs, "assistant") == 0 && cc105_truthy(json_obj_get(message, "tool_calls"))) {
                const json_t *content = json_obj_get(message, "content");
                int has_prose;
                if (content && content->type == JSON_STRING && content->str_val) {
                    const char *s = content->str_val;
                    while (*s && cc105_is_ws((unsigned char)*s)) s++;
                    has_prose = (*s != 0);
                } else {
                    has_prose = cc105_truthy(content);
                }
                if (!has_prose) continue;
                json_t *cm = json_object();
                for (size_t k = 0; k < message->c.count; k++) {
                    if (strcmp(message->c.keys[k], "tool_calls") == 0) continue;
                    json_set(cm, message->c.keys[k], json_copy(message->c.items[k]));
                }
                json_append(out_list, cm);
            } else {
                json_append(out_list, json_copy(message));
            }
        }
    }
    char *out = (char *)malloc(65536);
    if (!out) return strdup("[]");
    size_t pos = 0;
    out[0] = 0;
    cc103_render_sorted(out, 65536, &pos, out_list);
    json_free(out_list);
    return out;
}
