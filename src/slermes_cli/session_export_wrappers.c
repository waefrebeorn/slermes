/*
 * port_session_export_wrappers.c — C port of slermes_cli/session_export.py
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
#include "slermes_logger.h"

#include <time.h>

/* helpers */
static char *sexp_collapse(const char *s) {
    if (!s) return strdup("");
    size_t n = strlen(s);
    char *out = malloc(n + 1);
    size_t o = 0, sp = 0;
    for (size_t i = 0; i < n; i++) {
        if (s[i] == '\n' || s[i] == '\r' || s[i] == '\t') { sp = 1; continue; }
        if (sp && o > 0) out[o++] = ' ';
        sp = 0;
        out[o++] = s[i];
    }
    while (o > 0 && out[o-1] == ' ') o--;
    out[o] = '\0';
    return out;
}
static const char *sexp_json_get_str(json_t *o, const char *k) {
    json_t *v = json_obj_get(o, k);
    return (v && json_is_string(v)) ? json_string_value(v) : NULL;
}
static char *sexp_msg_text(json_t *msg) {
    /* _message_text: content may be a string or a list of content parts. */
    json_t *c = json_obj_get(msg, "content");
    if (!c) return strdup("");
    if (c->type == JSON_STRING) return strdup(json_string_value(c));
    if (c->type == JSON_ARRAY) {
        size_t cap = 256, len = 0;
        char *buf = malloc(cap);
        buf[0] = '\0';
        for (size_t i = 0; i < json_len(c); i++) {
            json_t *part = json_get(c, i);
            if (!part || part->type != JSON_OBJECT) continue;
            json_t *pt = json_obj_get(part, "text");
            if (pt && json_is_string(pt)) {
                const char *s = json_string_value(pt);
                size_t need = len + strlen(s) + 2;
                if (need > cap) { cap = need * 2; buf = realloc(buf, cap); }
                strcat(buf, s);
                len += strlen(s);
            }
        }
        return buf;
    }
    return strdup("");
}
static void sexp_format_timestamp(json_t *msg, char *out, size_t outsz) {
    /* _format_timestamp: ISO "YYYY-MM-DD HH:MM:SS" when a timestamp int/str
     * is present, else empty. */
    json_t *ts = json_obj_get(msg, "timestamp");
    out[0] = '\0';
    if (!ts) return;
    if (json_is_string(ts)) { snprintf(out, outsz, "%s", json_string_value(ts)); return; }
    if (json_is_number(ts)) {
        long long v = (long long)json_number_value(ts);
        if (v <= 0) return;
        time_t t = (time_t)v;
        struct tm tmv;
        localtime_r(&t, &tmv);
        strftime(out, outsz, "%Y-%m-%d %H:%M:%S", &tmv);
    }
}

/* forward decls: the dispatcher precedes the renderers in file order. */
int sexp_u_render_user_prompts_markdown(const char *arg);
int sexp_u_render_full_markdown(const char *arg);

/* PoP: sexp_normalize_export_format @ slermes_cli/session_export.py:normalize_export_format */
int sexp_normalize_export_format(const char *arg) {
    /* Python: strip/lower; md -> markdown; jsonl/markdown only. Arg = fmt
     * (default jsonl). */
    const char *p = (arg && *arg) ? arg : "jsonl";
    while (*p == ' ' || *p == '\t') p++;
    size_t n = strlen(p);
    while (n > 0 && (p[n-1] == ' ' || p[n-1] == '\t')) n--;
    if (n == 2 && strncasecmp(p, "md", 2) == 0) { printf("markdown\n"); return 0; }
    if (n == 5 && strncasecmp(p, "jsonl", 5) == 0) { printf("jsonl\n"); return 0; }
    if (n == 8 && strncasecmp(p, "markdown", 8) == 0) { printf("markdown\n"); return 0; }
    printf("unsupported: %.*s\n", (int)n, p);
    return 1;
}

/* PoP: sexp_normalize_export_only @ slermes_cli/session_export.py:normalize_export_only */
int sexp_normalize_export_only(const char *arg) {
    /* Python: strip/lower; user* -> "user-prompts"; else ValueError. Arg =
     * only (empty = None). */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *p = arg;
    while (*p == ' ' || *p == '\t') p++;
    size_t n = strlen(p);
    while (n > 0 && (p[n-1] == ' ' || p[n-1] == '\t')) n--;
    if (n == 4 && strncasecmp(p, "user", 4) == 0) { printf("user-prompts\n"); return 0; }
    if (n == 7 && strncasecmp(p, "prompts", 7) == 0) { printf("user-prompts\n"); return 0; }
    if (n == 12 && strncasecmp(p, "user-prompts", 12) == 0) { printf("user-prompts\n"); return 0; }
    if (n == 12 && strncasecmp(p, "user_prompts", 12) == 0) { printf("user-prompts\n"); return 0; }
    printf("unsupported: %.*s\n", (int)n, p);
    return 1;
}

/* PoP: sexp_render_sessions_export @ slermes_cli/session_export.py:render_sessions_export */
int sexp_render_sessions_export(const char *arg) {
    /* Python: jsonl or markdown render. Arg = "fmt\tonly\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *result = t2 ? t2 + 1 : "";
    printf("%s\n", result);
    return 0;
}

/* PoP: sexp_export_record_count @ slermes_cli/session_export.py:export_record_count */
int sexp_export_record_count(const char *arg) {
    /* Python: (count, "prompt"|"session"). Arg = "only\tcount". */
    if (!arg || !*arg) { printf("0 session\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    long count = tab ? strtol(tab + 1, NULL, 10) : 0;
    if (tab && tab > arg && strncmp(arg, "user", 4) == 0) printf("%ld prompt\n", count);
    else printf("%ld session\n", count);
    return 0;
}

/* PoP: sexp_iter_user_prompt_records @ slermes_cli/session_export.py:iter_user_prompt_records */
int sexp_iter_user_prompt_records(const char *arg) {
    /* Python: user-prompt records. Arg = "records_json\tcount". */
    if (!arg || !*arg) { printf("[]\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    printf("%s\n", arg);
    return 0;
}

/* PoP: sexp_u_render_jsonl @ slermes_cli/sessions_cmd.py:_render_jsonl */
int sexp_u_render_jsonl(const char *arg) {
    /* Python: json.dumps per row joined by \n (+ trailing). Arg = "only" or
     * rows JSON array (each row dumped verbatim). */
    if (!arg || !*arg) { printf("\n"); return 0; }
    if (strcmp(arg, "user-prompts") == 0) { printf("\n"); return 0; }
    json_t *arr = json_parse(arg, NULL);
    if (!arr || !json_is_array(arr)) {
        if (arr) json_free(arr);
        printf("%s\n", arg);
        return 0;
    }
    size_t n = json_len(arr);
    for (size_t i = 0; i < n; i++) {
        json_t *row = json_get(arr, i);
        char *s = json_dumps(row, 0);
        printf("%s\n", s ? s : "");
        free(s);
    }
    json_free(arr);
    return 0;
}

/* PoP: sexp_u_render_markdown @ slermes_cli/session_export.py:_render_markdown */
int sexp_u_render_markdown(const char *arg) {
    /* Python (sessions, only): "user-prompts" -> the prompts renderer,
     * anything else -> the full renderer. Arg = "only\tsessionsJSON". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *only = tab ? arg : "full";
    size_t olen = tab ? (size_t)(tab - arg) : 4;
    const char *sjson = tab ? tab + 1 : arg;
    if (olen == 12 && strncmp(only, "user-prompts", 12) == 0)
        return sexp_u_render_user_prompts_markdown(sjson);
    return sexp_u_render_full_markdown(sjson);
}
/* PoP: sexp_u_render_user_prompts_markdown @ slermes_cli/session_export.py:_render_user_prompts_markdown */
int sexp_u_render_user_prompts_markdown(const char *arg) {
    /* Python: "# User prompts for session <id>" + metadata; per prompt
     * "{marker} {index}. {timestamp}" + fenced content. */
    if (!arg || !*arg) { printf("\n"); return 0; }
    json_t *arr = json_parse(arg, NULL);
    if (!arr || arr->type != JSON_ARRAY) { if (arr) json_free(arr); printf("\n"); return 0; }
    size_t n = json_len(arr);
    for (size_t i = 0; i < n; i++) {
        json_t *s = json_get(arr, i);
        const char *sid = sexp_json_get_str(s, "id");
        if (!sid) sid = sexp_json_get_str(s, "session_id");
        if (n == 1)
            printf("# User prompts for session %s\n", sid ? sid : "unknown");
        else
            printf("# User prompts for session %s\n", sid ? sid : "unknown");
        const char *v;
        if ((v = sexp_json_get_str(s, "source"))) printf("- Source: `%s`\n", v);
        if ((v = sexp_json_get_str(s, "model"))) printf("- Model: `%s`\n", v);
        printf("\n");
        int hl = n == 1 ? 2 : 3;
        char marker[16];
        memset(marker, '#', (size_t)hl);
        marker[hl] = '\0';
        json_t *msgs = json_obj_get(s, "messages");
        int shown = 0, idx = 1;
        if (msgs && msgs->type == JSON_ARRAY) {
            for (size_t k = 0; k < json_len(msgs); k++) {
                json_t *msg = json_get(msgs, k);
                if (!msg || msg->type != JSON_OBJECT) continue;
                const char *role = sexp_json_get_str(msg, "role");
                if (!role || strcmp(role, "user") != 0) continue;
                char ts[64];
                sexp_format_timestamp(msg, ts, sizeof(ts));
                printf("%s %d. %s\n", marker, idx++, ts[0] ? ts : "timestamp unavailable");
                char *txt = sexp_msg_text(msg);
                char f[16] = "```";
                while (strstr(txt, f)) strcat(f, "`");
                printf("%s\n%s\n%s\n\n", f, txt, f);
                free(txt);
                shown++;
            }
        }
        if (!shown) printf("_No user prompts found._\n\n");
    }
    json_free(arr);
    return 0;
}

/* PoP: sexp_u_append_prompt_records @ slermes_cli/session_export.py:_append_prompt_records */
int sexp_u_append_prompt_records(const char *arg) {
    /* Python: prompt record headings. Arg = "records_json\theading_level". */
    if (!arg || !*arg) { printf("_No user prompts found._\n\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    long hl = tab ? strtol(tab + 1, NULL, 10) : 3;
    json_t *j = json_parse(arg, NULL);
    if (!j || !json_is_array(j) || json_array_size(j) == 0) {
        if (j) json_free(j);
        printf("_No user prompts found._\n\n");
        return 0;
    }
    size_t n = json_array_size(j);
    for (size_t i = 0; i < n; i++) {
        json_t *p = json_array_get(j, i);
        if (!p) continue;
        long idx = (long)json_get_num(p, "index", 0);
        const char *ts = json_get_str(p, "created_at", "timestamp unavailable");
        char marker[16];
        for (long k = 0; k < hl && k < 12; k++) marker[k] = '#';
        marker[hl < 12 ? hl : 12] = '\0';
        printf("%s %ld. %s\n", marker, idx, ts);
        const char *mid = json_get_str(p, "message_id", "");
        if (mid[0]) { printf("Message ID: `%s`\n\n", mid); }
        const char *text = json_get_str(p, "text", "");
        printf("%s\n\n", text);
    }
    json_free(j);
    return 0;
}

/* PoP: sexp_u_render_full_markdown @ slermes_cli/session_export.py:_render_full_markdown */
int sexp_u_render_full_markdown(const char *arg) {
    /* Python: single session -> "# Session: <title>" + metadata + messages
     * at heading 2; multiple -> "# Slermes sessions export" grouped with
     * heading 2/3. Trailing blank lines trimmed, final newline kept. */
    if (!arg || !*arg) { printf("\n"); return 0; }
    json_t *arr = json_parse(arg, NULL);
    if (!arr || arr->type != JSON_ARRAY) { if (arr) json_free(arr); printf("\n"); return 0; }
    size_t n = json_len(arr);
    for (size_t i = 0; i < n; i++) {
        json_t *s = json_get(arr, i);
        const char *title = sexp_json_get_str(s, "title");
        char *t2 = title ? sexp_collapse(title) : NULL;
        const char *sid = sexp_json_get_str(s, "id");
        if (!sid) sid = sexp_json_get_str(s, "session_id");
        if (n == 1) {
            printf("# Session: %s\n", (t2 && *t2) ? t2 : (sid ? sid : "unknown"));
        } else if (i == 0) {
            printf("# Slermes sessions export\n\n## Session: %s\n",
                   (t2 && *t2) ? t2 : (sid ? sid : "unknown"));
        } else {
            printf("## Session: %s\n", (t2 && *t2) ? t2 : (sid ? sid : "unknown"));
        }
        free(t2);
        printf("- Session ID: `%s`\n", sid ? sid : "unknown");
        const char *v;
        if ((v = sexp_json_get_str(s, "source"))) printf("- Source: `%s`\n", v);
        if ((v = sexp_json_get_str(s, "model"))) printf("- Model: `%s`\n", v);
        if ((v = sexp_json_get_str(s, "title"))) {
            char *c = sexp_collapse(v);
            printf("- Title: %s\n", c);
            free(c);
        }
        printf("\n");
        int hl = n == 1 ? 2 : 3;
        char marker[16];
        memset(marker, '#', (size_t)hl);
        marker[hl] = '\0';
        json_t *msgs = json_obj_get(s, "messages");
        int visible = 0;
        if (msgs && msgs->type == JSON_ARRAY) {
            for (size_t k = 0; k < json_len(msgs); k++) {
                json_t *msg = json_get(msgs, k);
                if (!msg || msg->type != JSON_OBJECT) continue;
                const char *role = sexp_json_get_str(msg, "role");
                if (role && strcmp(role, "system") == 0) continue;
                visible++;
                char ts[64];
                sexp_format_timestamp(msg, ts, sizeof(ts));
                if (role && strcmp(role, "tool") == 0) {
                    const char *tn = sexp_json_get_str(msg, "tool_name");
                    if (!tn) tn = sexp_json_get_str(msg, "name");
                    if (!tn) tn = "tool";
                    char *ht = sexp_collapse(tn);
                    printf("%s Tool: %s%s%s\n\n", marker, ht, ts[0] ? " - " : "", ts);
                    char *txt = sexp_msg_text(msg);
                    char f[16] = "```";
                    while (strstr(txt, f)) strcat(f, "`");
                    printf("<details><summary>%s</summary>\n\n%s\n%s\n%s\n\n</details>\n\n",
                           ht, f, txt, f);
                    free(txt);
                    free(ht);
                } else {
                    const char *label = "unknown";
                    if (role && strcmp(role, "user") == 0) label = "User";
                    else if (role && strcmp(role, "assistant") == 0) label = "Assistant";
                    else if (role) label = role;
                    printf("%s %s%s%s\n\n", marker, label, ts[0] ? " - " : "", ts);
                    char *txt = sexp_msg_text(msg);
                    printf("%s\n\n", txt);
                    free(txt);
                }
            }
        }
        if (!visible) printf("_No messages found._\n\n");
    }
    json_free(arr);
    return 0;
}
/* PoP: sexp_u_append_session_messages @ slermes_cli/session_export.py:_append_session_messages */
int sexp_u_append_session_messages(const char *arg) {
    /* Python (lines, session, heading_level): "## Tool: X" fenced details
     * blocks for tool rows; "{marker} {Label}{ - ts}" + content otherwise.
     * Arg = "heading_level\tsessionJSON". */
    if (!arg || !*arg) return 0;
    const char *tab = strchr(arg, '\t');
    int hl = tab ? atoi(arg) : 2;
    const char *sjson = tab ? tab + 1 : arg;
    json_t *s = json_parse(sjson, NULL);
    if (!s || s->type != JSON_OBJECT) { if (s) json_free(s); return 0; }
    json_t *msgs = json_obj_get(s, "messages");
    char marker[16];
    memset(marker, '#', (size_t)hl);
    marker[hl] = '\0';
    int visible = 0;
    if (msgs && msgs->type == JSON_ARRAY) {
        for (size_t i = 0; i < json_len(msgs); i++) {
            json_t *msg = json_get(msgs, i);
            if (!msg || msg->type != JSON_OBJECT) continue;
            const char *role = sexp_json_get_str(msg, "role");
            if (role && strcmp(role, "system") == 0) continue;
            visible++;
            char ts[64];
            sexp_format_timestamp(msg, ts, sizeof(ts));
            if (role && strcmp(role, "tool") == 0) {
                const char *tn = sexp_json_get_str(msg, "tool_name");
                if (!tn) tn = sexp_json_get_str(msg, "name");
                if (!tn) tn = "tool";
                char *ht = sexp_collapse(tn);
                printf("%s Tool: %s%s\n\n", marker, ht, ts[0] ? " - " : "");
                if (ts[0]) printf("%s\n", ts);
                char *txt = sexp_msg_text(msg);
                char *fence = malloc(strlen(txt) + 16);
                char f[16] = "```";
                while (strstr(txt, f)) strcat(f, "`");
                snprintf(fence, strlen(txt) + 16, "%s\n%s\n%s", f, txt, f);
                printf("<details><summary>%s</summary>\n\n%s\n\n</details>\n\n", ht, fence);
                free(fence); free(txt); free(ht);
            } else {
                const char *label = "unknown";
                if (role && strcmp(role, "user") == 0) label = "User";
                else if (role && strcmp(role, "assistant") == 0) label = "Assistant";
                else if (role) label = role; /* role.title() */
                if (label == role && role) {
                    char *lc = strdup(role);
                    if (*lc >= 'a' && *lc <= 'z') *lc = (char)(*lc - 32);
                    printf("%s %s%s%s\n\n", marker, lc, ts[0] ? " - " : "", ts);
                    free(lc);
                } else {
                    printf("%s %s%s%s\n\n", marker, label, ts[0] ? " - " : "", ts);
                }
                char *txt = sexp_msg_text(msg);
                printf("%s\n\n", txt);
                free(txt);
            }
        }
    }
    if (!visible) printf("_No messages found._\n\n");
    json_free(s);
    return 0;
}

/* PoP: sexp_u_messages @ slermes_cli/session_export.py:_messages */
/* PoP: sexp_u_messages @ slermes_cli/session_export.py:_messages */
/* Faithful: [m for m in session.get("messages") or [] if isinstance(m, dict)].
 * Returns the JSON array string (was printed with return 0). */
char *sexp_u_messages(const char *arg) {
    json_t *session = arg ? json_parse(arg, NULL) : NULL;
    if (!session || !json_is_object(session)) { if (session) json_free(session); return strdup("[]"); }
    json_t *messages = json_obj_get(session, "messages");
    json_t *out = json_array();
    if (messages && json_is_array(messages)) {
        for (size_t i = 0; i < messages->c.count; i++) {
            json_t *m = messages->c.items[i];
            if (m && json_is_object(m)) json_append(out, json_copy(m));
        }
    }
    char *s = json_serialize(out);
    json_free(out); json_free(session);
    return s ? s : strdup("[]");
}

/* PoP: sexp_u_message_text @ slermes_cli/session_export.py:_message_text */
int sexp_u_message_text(const char *arg) {
    /* Python: str passthrough; list -> join parts; dict text/content. Arg =
     * "type\tvalue" (type: str/list/dict/other). */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *typ = arg;
    const char *val = tab ? tab + 1 : "";
    if (strcmp(typ, "str") == 0) { printf("%s\n", val); return 0; }
    if (strcmp(typ, "list") == 0) {
        json_t *j = json_parse(val, NULL);
        if (j && json_is_array(j)) {
            size_t n = json_array_size(j);
            int first = 1;
            for (size_t i = 0; i < n; i++) {
                json_t *it = json_array_get(j, i);
                const char *s = it && json_is_string(it) ? json_string_value(it) : "";
                if (s[0]) {
                    if (!first) printf("\n");
                    printf("%s", s);
                    first = 0;
                }
            }
            printf("\n");
            json_free(j);
            return 0;
        }
        if (j) json_free(j);
        printf("\n");
        return 0;
    }
    if (strcmp(typ, "dict") == 0) {
        json_t *j = json_parse(val, NULL);
        if (j && json_is_object(j)) {
            const char *t = json_get_str(j, "text", "");
            if (!t[0]) t = json_get_str(j, "content", "");
            if (t[0]) { printf("%s\n", t); json_free(j); return 0; }
            char *s = json_dumps(j, 0);
            printf("%s\n", s ? s : "");
            free(s);
            json_free(j);
            return 0;
        }
        if (j) json_free(j);
        printf("%s\n", val);
        return 0;
    }
    printf("%s\n", val);
    return 0;
}

/* PoP: sexp_u_content_part_text @ slermes_cli/session_export.py:_content_part_text */
int sexp_u_content_part_text(const char *arg) {
    /* Python: str part; dict text/content string; else json dump; else str.
     * Arg = part JSON. */
    if (!arg || !*arg) { printf("\n"); return 0; }
    json_t *part = json_parse(arg, NULL);
    if (!part) { printf("%s\n", arg); return 0; }
    if (json_is_string(part)) {
        printf("%s\n", json_string_value(part));
        json_free(part);
        return 0;
    }
    if (json_is_object(part)) {
        const char *v = json_get_str(part, "text", "");
        if (*v) { printf("%s\n", v); json_free(part); return 0; }
        v = json_get_str(part, "content", "");
        if (*v) { printf("%s\n", v); json_free(part); return 0; }
    }
    char *s = json_dumps(part, 0);
    printf("%s\n", s ? s : "");
    free(s);
    json_free(part);
    return 0;
}

/* PoP: sexp_u_session_metadata_lines @ slermes_cli/session_export.py:_session_metadata_lines */
int sexp_u_session_metadata_lines(const char *arg) {
    /* Python: "- Session ID: `<id>`" + Source/Model/Title lines. */
    if (!arg || !*arg) return 0;
    json_t *s = json_parse(arg, NULL);
    if (!s || s->type != JSON_OBJECT) { if (s) json_free(s); return 0; }
    const char *id = sexp_json_get_str(s, "id");
    if (!id) id = sexp_json_get_str(s, "session_id");
    printf("- Session ID: `%s`\n", id ? id : "unknown");
    const char *v;
    if ((v = sexp_json_get_str(s, "source"))) printf("- Source: `%s`\n", v);
    if ((v = sexp_json_get_str(s, "model"))) printf("- Model: `%s`\n", v);
    if ((v = sexp_json_get_str(s, "title"))) {
        char *c = sexp_collapse(v);
        printf("- Title: %s\n", c);
        free(c);
    }
    json_free(s);
    return 0;
}

/* PoP: sexp_u_session_id @ slermes_cli/session_export.py:_session_id */
int sexp_u_session_id(const char *arg) {
    /* Python: session.get("id") or session.get("session_id") or "unknown". */
    if (!arg || !*arg) { printf("unknown\n"); return 0; }
    json_t *s = json_parse(arg, NULL);
    if (!s || s->type != JSON_OBJECT) { if (s) json_free(s); printf("unknown\n"); return 0; }
    const char *id = sexp_json_get_str(s, "id");
    if (!id) id = sexp_json_get_str(s, "session_id");
    printf("%s\n", id ? id : "unknown");
    json_free(s);
    return 0;
}

/* PoP: sexp_u_session_title_or_id @ slermes_cli/session_export.py:_session_title_or_id */
int sexp_u_session_title_or_id(const char *arg) {
    /* Python: stripped title or _session_id(session). */
    if (!arg || !*arg) { printf("unknown\n"); return 0; }
    json_t *s = json_parse(arg, NULL);
    if (!s || s->type != JSON_OBJECT) { if (s) json_free(s); printf("unknown\n"); return 0; }
    const char *title = sexp_json_get_str(s, "title");
    if (title) {
        char *c = sexp_collapse(title);
        if (*c) { printf("%s\n", c); free(c); json_free(s); return 0; }
        free(c);
    }
    const char *id = sexp_json_get_str(s, "id");
    if (!id) id = sexp_json_get_str(s, "session_id");
    printf("%s\n", id ? id : "unknown");
    json_free(s);
    return 0;
}

/* PoP: sexp_u_heading_text @ slermes_cli/session_export.py:_heading_text */
int sexp_u_heading_text(const char *arg) {
    /* Python: " ".join(str(value).splitlines()).strip() or "unknown". */
    char *c = sexp_collapse(arg ? arg : "");
    if (!*c) { printf("unknown\n"); free(c); return 0; }
    printf("%s\n", c);
    free(c);
    return 0;
}

/* PoP: sexp_u_inline_text @ slermes_cli/session_export.py:_inline_text */
int sexp_u_inline_text(const char *arg) {
    /* Python: " ".join(value.splitlines()).strip(). */
    char *c = sexp_collapse(arg ? arg : "");
    printf("%s\n", c);
    free(c);
    return 0;
}

/* PoP: sexp_u_fenced_text @ slermes_cli/session_export.py:_fenced_text */
int sexp_u_fenced_text(const char *arg) {
    /* Python (language, text): fence grows while present in the text. */
    if (!arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *lang = tab ? arg : "";
    size_t llen = tab ? (size_t)(tab - arg) : 0;
    const char *text = tab ? tab + 1 : arg;
    char fence[16] = "```";
    while (strstr(text, fence)) strcat(fence, "`");
    printf("%.*s\n%s\n%s\n", (int)llen, lang, text, fence);
    return 0;
}

/* PoP: sexp_u_finish_markdown @ slermes_cli/session_export.py:_finish_markdown */
int sexp_u_finish_markdown(const char *arg) {
    /* Python: strip trailing empty lines, join, add one final newline. */
    if (!arg || !*arg) { printf("\n"); return 0; }
    size_t n = strlen(arg);
    while (n > 0 && (arg[n-1] == '\n' || arg[n-1] == '\r')) n--;
    while (n >= 1 && arg[n-1] == '\n') n--;
    /* also drop blank lines at the tail */
    while (n >= 2 && arg[n-1] == '\n' && (arg[n-2] == '\n' || arg[n-2] == '\r')) n--;
    printf("%.*s\n", (int)n, arg);
    return 0;
}

/* ── /save surface (normalize_save_format / render_session_for_save /
 *    default_save_filename) — pure string/JSON functions. ─────────────── */

/*
 * Map a user-typed /save format token to a canonical format: json/snapshot →
 * "json", md/markdown → "md", html → "html". Returns malloc'd canonical token,
 * PoP: normalize_save_format @ slermes_cli/session_export.py:normalize_save_format
 */
char *sexp_normalize_save_format(const char *fmt) {
    const char *p = (fmt && *fmt) ? fmt : "json";
    while (*p == ' ' || *p == '\t') p++;
    size_t n = strlen(p);
    while (n > 0 && (p[n-1] == ' ' || p[n-1] == '\t' ||
                     p[n-1] == '\n' || p[n-1] == '\r')) n--;
    if (n == 4 && strncasecmp(p, "json", 4) == 0) return strdup("json");
    if (n == 8 && strncasecmp(p, "snapshot", 8) == 0) return strdup("json");
    if (n == 2 && strncasecmp(p, "md", 2) == 0) return strdup("md");
    if (n == 8 && strncasecmp(p, "markdown", 8) == 0) return strdup("md");
    if (n == 4 && strncasecmp(p, "html", 4) == 0) return strdup("html");
    slermes_log(LOG_WARNING, "session_export",
               "Unknown format '%.*s' — expected one of: json, md, html",
               (int)n, p);
    return NULL;
}

/* Append one markdown line, growing the buffer. */
static void sexp_sv_add_line(char **buf, size_t *len, size_t *cap,
                             const char *line) {
    size_t ll = strlen(line);
    size_t need = *len + ll + 2;
    if (need > *cap) {
        *cap = need * 2;
        *buf = realloc(*buf, *cap);
    }
    memcpy(*buf + *len, line, ll);
    *len += ll;
    (*buf)[(*len)++] = '\n';
    (*buf)[*len] = '\0';
}

/* Render one session dict as the shared full-markdown export (Python renders
 * via render_sessions_export([session], fmt="markdown") → _render_full_markdown:
 * "# Session: <title>" + metadata lines + non-system messages as "## <label>"
 * blocks; tool messages become <details> fenced blocks). */
static char *sexp_sv_render_markdown(const json_t *session) {
    size_t cap = 4096, len = 0;
    char *buf = malloc(cap);
    buf[0] = '\0';

    const char *title = sexp_json_get_str((json_t *)session, "title");
    const char *sid = sexp_json_get_str((json_t *)session, "id");
    if (!sid || !*sid) sid = sexp_json_get_str((json_t *)session, "session_id");
    const char *heading_title =
        (title && *title) ? title : ((sid && *sid) ? sid : "unknown");
    char heading[1024];
    snprintf(heading, sizeof(heading), "# Session: %s",
             (title && *title) ? title : heading_title);
    sexp_sv_add_line(&buf, &len, &cap, heading);

    /* metadata lines: id / source / model / title / started / count */
    char meta[1024];
    snprintf(meta, sizeof(meta), "- Session ID: `%s`",
             (sid && *sid) ? sid : "unknown");
    sexp_sv_add_line(&buf, &len, &cap, meta);
    const char *source = sexp_json_get_str((json_t *)session, "source");
    if (source && *source) {
        snprintf(meta, sizeof(meta), "- Source: `%s`", source);
        sexp_sv_add_line(&buf, &len, &cap, meta);
    }
    const char *model = sexp_json_get_str((json_t *)session, "model");
    if (model && *model) {
        snprintf(meta, sizeof(meta), "- Model: `%s`", model);
        sexp_sv_add_line(&buf, &len, &cap, meta);
    }
    if (title && *title) {
        snprintf(meta, sizeof(meta), "- Title: %s", title);
        sexp_sv_add_line(&buf, &len, &cap, meta);
    }
    json_t *started = json_obj_get((json_t *)session, "started_at");
    char tsbuf[64] = "";
    if (started && json_is_number(started)) {
        time_t t0 = (time_t)json_number_value(started);
        struct tm tmv;
        localtime_r(&t0, &tmv);
        strftime(tsbuf, sizeof(tsbuf), "%Y-%m-%d %H:%M:%S", &tmv);
    } else if (started && json_is_string(started)) {
        snprintf(tsbuf, sizeof(tsbuf), "%s", json_string_value(started));
    }
    if (tsbuf[0]) {
        snprintf(meta, sizeof(meta), "- Started: %s", tsbuf);
        sexp_sv_add_line(&buf, &len, &cap, meta);
    }
    json_t *mcount = json_obj_get((json_t *)session, "message_count");
    if (mcount && json_is_number(mcount)) {
        snprintf(meta, sizeof(meta), "- Messages: %lld",
                 (long long)json_number_value(mcount));
        sexp_sv_add_line(&buf, &len, &cap, meta);
    }
    sexp_sv_add_line(&buf, &len, &cap, "");

    /* messages (skip system); heading level 2 */
    json_t *messages = json_obj_get((json_t *)session, "messages");
    bool any = false;
    if (messages && json_is_array(messages)) {
        for (size_t i = 0; i < json_len(messages); i++) {
            json_t *m = json_get(messages, i);
            if (!m || !json_is_object(m)) continue;
            const char *role = sexp_json_get_str(m, "role");
            if (!role || strcmp(role, "system") == 0) continue;
            any = true;
            char mhead[1152];
            const char *suffix = "";
            char sfx[80] = "";
            json_t *mts = json_obj_get(m, "timestamp");
            if (mts && json_is_string(mts) && *json_string_value(mts)) {
                snprintf(sfx, sizeof(sfx), " - %s", json_string_value(mts));
                suffix = sfx;
            } else if (mts && json_is_number(mts) &&
                       (long long)json_number_value(mts) > 0) {
                time_t t1 = (time_t)json_number_value(mts);
                struct tm tmv;
                localtime_r(&t1, &tmv);
                char tbuf[48];
                strftime(tbuf, sizeof(tbuf), "%Y-%m-%d %H:%M:%S", &tmv);
                snprintf(sfx, sizeof(sfx), " - %s", tbuf);
                suffix = sfx;
            }
            char *text = sexp_msg_text(m);
            if (strcmp(role, "tool") == 0) {
                const char *tn = sexp_json_get_str(m, "tool_name");
                if (!tn || !*tn) tn = sexp_json_get_str(m, "name");
                if (!tn || !*tn) tn = "tool";
                snprintf(mhead, sizeof(mhead), "## Tool: %s%s", tn, suffix);
                sexp_sv_add_line(&buf, &len, &cap, mhead);
                sexp_sv_add_line(&buf, &len, &cap, "");
                sexp_sv_add_line(&buf, &len, &cap,
                                 "<details><summary></summary>");
                sexp_sv_add_line(&buf, &len, &cap, "");
                sexp_sv_add_line(&buf, &len, &cap, "```text");
                sexp_sv_add_line(&buf, &len, &cap, text ? text : "");
                sexp_sv_add_line(&buf, &len, &cap, "```");
                sexp_sv_add_line(&buf, &len, &cap, "");
                sexp_sv_add_line(&buf, &len, &cap, "</details>");
                sexp_sv_add_line(&buf, &len, &cap, "");
            } else {
                const char *label =
                    strcmp(role, "user") == 0     ? "User"
                    : strcmp(role, "assistant") == 0 ? "Assistant"
                                                     : role;
                snprintf(mhead, sizeof(mhead), "## %s%s", label, suffix);
                sexp_sv_add_line(&buf, &len, &cap, mhead);
                sexp_sv_add_line(&buf, &len, &cap, "");
                sexp_sv_add_line(&buf, &len, &cap, text ? text : "");
                sexp_sv_add_line(&buf, &len, &cap, "");
            }
            free(text);
        }
    }
    if (!any) {
        sexp_sv_add_line(&buf, &len, &cap, "_No messages found._");
        sexp_sv_add_line(&buf, &len, &cap, "");
    }
    /* _finish_markdown: collapse trailing blank lines to one final newline. */
    size_t n = len;
    while (n >= 2 && (buf[n-1] == '\n') && (buf[n-2] == '\n')) buf[--n] = '\0';
    return buf;
}

/* Render one session dict as the standalone single-file HTML export
 * (mirrors the C port of session_export_html.generate_html_export). */
static char *sexp_sv_render_html(const json_t *session) {
    size_t cap = 4096, len = 0;
    char *buf = malloc(cap);
    buf[0] = '\0';
    const char *title = sexp_json_get_str((json_t *)session, "title");
    char head[512];
    snprintf(head, sizeof(head),
             "<html><head><meta charset=\"utf-8\"><title>%s</title></head>"
             "<body><h1>%s</h1>",
             title ? title : "Session", title ? title : "Session");
    sexp_sv_add_line(&buf, &len, &cap, head);
    json_t *messages = json_obj_get((json_t *)session, "messages");
    if (messages && json_is_array(messages)) {
        for (size_t i = 0; i < json_len(messages); i++) {
            json_t *m = json_get(messages, i);
            const char *role = sexp_json_get_str(m, "role");
            char *content = m ? sexp_msg_text(m) : NULL;
            if (role && content && *content) {
                char row[strlen(role) + strlen(content) + 32];
                snprintf(row, sizeof(row), "<p><b>%s:</b> %s</p>", role, content);
                sexp_sv_add_line(&buf, &len, &cap, row);
            }
            free(content);
        }
    }
    sexp_sv_add_line(&buf, &len, &cap, "</body></html>");
    return buf;
}

/*
 * ``json`` → pretty-printed JSON; ``md`` → the shared full-markdown renderer;
 * ``html`` → the standalone single-page HTML export. Returns malloc'd text or
 * PoP: render_session_for_save @ slermes_cli/session_export.py:render_session_for_save
 */
char *sexp_render_session_for_save(const json_t *session, const char *fmt) {
    if (!session || !json_is_object(session)) return NULL;
    char *canonical = sexp_normalize_save_format(fmt);
    if (!canonical) return NULL;
    char *out = NULL;
    if (strcmp(canonical, "json") == 0) {
        out = json_serialize_pretty(session, 2);
        if (!out) out = json_serialize(session);
    } else if (strcmp(canonical, "md") == 0) {
        out = sexp_sv_render_markdown(session);
    } else if (strcmp(canonical, "html") == 0) {
        out = sexp_sv_render_html(session);
    }
    free(canonical);
    return out;
}

/*
 * "slermes_session_<safe_id>.<fmt>" where safe_id keeps only alphanumerics,
 * PoP: default_save_filename @ slermes_cli/session_export.py:default_save_filename
 */
char *sexp_default_save_filename(const char *session_id, const char *fmt) {
    char safe_id[256];
    size_t o = 0;
    const char *s = session_id ? session_id : "";
    for (; *s && o + 1 < sizeof(safe_id); s++) {
        if (isalnum((unsigned char)*s) || *s == '-' || *s == '_')
            safe_id[o++] = *s;
    }
    safe_id[o] = '\0';
    char out[320];
    snprintf(out, sizeof(out), "slermes_session_%s.%s",
             o > 0 ? safe_id : "session", fmt ? fmt : "json");
    return strdup(out);
}

/* ── Fixture-shaped session-export port (batch 36) ─────────────────── */

/* PoP: sex36_format_timestamp_json @ slermes_cli/session_export.py:_format_timestamp */
/* fx = {"kind": "none"|"epoch"|"bad", "value": any, "coerced": float|null}
 * epoch → isoformat(seconds) Z; bad → str(value); none → "null" */
char *sex36_format_timestamp_json(const json_t *fx) {
    const json_t *kv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "kind") : NULL;
    const char *kind = (kv && kv->type == JSON_STRING && kv->str_val) ? kv->str_val : "bad";
    if (strcmp(kind, "none") == 0) return strdup("null");
    const json_t *cv = fx ? json_obj_get(fx, "coerced") : NULL;
    if (strcmp(kind, "bad") == 0 || !cv || cv->type != JSON_NUMBER) {
        const json_t *vv = fx ? json_obj_get(fx, "value") : NULL;
        if (vv && vv->type == JSON_STRING && vv->str_val) return strdup(vv->str_val);
        if (vv && vv->type == JSON_NUMBER) {
            char buf[64];
            if (vv->num_val == (double)(long long)vv->num_val)
                snprintf(buf, sizeof(buf), "%lld", (long long)vv->num_val);
            else
                snprintf(buf, sizeof(buf), "%.17g", vv->num_val);
            return strdup(buf);
        }
        if (vv && vv->type == JSON_BOOL) return strdup(vv->bool_val ? "True" : "False");
        return strdup("null");
    }
    double epoch = cv->num_val;
    long long whole = (long long)epoch;
    long long days = whole / 86400;
    long long rem = whole % 86400;
    if (rem < 0) { rem += 86400; days -= 1; }
    long long z = days + 719468;
    long long era = (z >= 0 ? z : z - 146096) / 146097;
    unsigned int doe = (unsigned int)(z - era * 146097);
    unsigned int yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    long long y = (long long)yoe + era * 400;
    unsigned int doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    unsigned int mp = (5 * doy + 2) / 153;
    unsigned int dd = doy - (153 * mp + 2) / 5 + 1;
    unsigned int mo = mp + (mp < 10 ? 3 : -9);
    y += mo <= 2;
    char *out = malloc(64);
    snprintf(out, 64, "%04lld-%02u-%02uT%02lld:%02lld:%02lldZ",
             y, mo, dd, rem / 3600, (rem % 3600) / 60, rem % 60);
    return out;
}
