/*
 * port_session_recap.c — Faithful C11 port of slermes_cli/session_recap.py
 *
 * Pure session-recap computation from in-memory conversation history.
 * Messages modeled as libjson arrays/objects.
 */

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "json.h"
#include "session_recap.h"
#include <slermes_json.h>
#include "slermes_core_types.h"

/* PoP: session_coerce_text @ slermes_cli/session_recap.py:_coerce_text */
void session_coerce_text(const json_t *value, char *out, size_t out_cap) {
    out[0] = '\0';
    if (!value) return;
    if (value->type == JSON_STRING) {
        if (value->str_val) { strncpy(out, value->str_val, out_cap-1); out[out_cap-1]='\0'; }
        return;
    }
    if (value->type == JSON_ARRAY) {
        size_t n = json_len(value);
        size_t off = 0;
        for (size_t i = 0; i < n; i++) {
            json_t *block = json_get(value, i);
            if (!block) continue;
            const char *text = NULL;
            int is_str_block = block->type == JSON_STRING;
            if (is_str_block) text = block->str_val;
            else if (block->type == JSON_OBJECT) {
                const json_t *t = json_obj_get(block, "text");
                if (t && t->type == JSON_STRING) text = t->str_val;
            }
            /* LIVE: str blocks are always collected; dict blocks need truthy
             * text ("\n".join over all collected parts). */
            if (text && (is_str_block || text[0])) {
                size_t tl = strlen(text);
                if (off + tl + 1 < out_cap) {
                    if (off > 0) { out[off++] = '\n'; }
                    memcpy(out + off, text, tl);
                    off += tl;
                    out[off] = '\0';
                }
            }
        }
        return;
    }
    /* str(value) — for non-string/non-list, Python does str(value) */
    snprintf(out, out_cap, "%s", value->type == JSON_NUMBER ? "number" :
             value->type == JSON_BOOL ? "bool" :
             value->type == JSON_NULL ? "null" : "object");
}

/* PoP: session_tool_call_name_and_args @ slermes_cli/session_recap.py:_tool_call_name_and_args */
void session_tool_call_name_and_args(const json_t *tool_call, char *name_out, size_t name_cap, json_t **args_out) {
    name_out[0] = '\0';
    *args_out = json_object();
    if (!tool_call || tool_call->type != JSON_OBJECT) return;
    const json_t *fn = json_obj_get(tool_call, "function");
    if (!fn || fn->type != JSON_OBJECT) return;
    const json_t *name = json_obj_get(fn, "name");
    if (name && name->type == JSON_STRING && name->str_val) {
        strncpy(name_out, name->str_val, name_cap-1);
        name_out[name_cap-1] = '\0';
    }
    const json_t *raw_args = json_obj_get(fn, "arguments");
    if (raw_args) {
        if (raw_args->type == JSON_OBJECT) {
            json_free(*args_out);
            *args_out = json_copy(raw_args);
            return;
        }
        if (raw_args->type == JSON_STRING && raw_args->str_val && raw_args->str_val[0]) {
            json_t *parsed = json_parse(raw_args->str_val, NULL);
            if (parsed && parsed->type == JSON_OBJECT) {
                json_free(*args_out);
                *args_out = parsed;
            } else {
                if (parsed) json_free(parsed);
            }
            return;
        }
    }
}

/* PoP: session_count_visible_turns @ slermes_cli/session_recap.py:_count_visible_turns */
void session_count_visible_turns(const json_t *messages, int *users, int *assistants, int *tools) {
    *users = *assistants = *tools = 0;
    if (!messages || messages->type != JSON_ARRAY) return;
    size_t n = json_len(messages);
    for (size_t i = 0; i < n; i++) {
        json_t *msg = json_get(messages, i);
        if (!msg || msg->type != JSON_OBJECT) continue;
        const json_t *role = json_obj_get(msg, "role");
        if (!role || role->type != JSON_STRING) continue;
        if (strcmp(role->str_val, "user") == 0) (*users)++;
        else if (strcmp(role->str_val, "assistant") == 0) (*assistants)++;
        else if (strcmp(role->str_val, "tool") == 0) (*tools)++;
    }
}

/* PoP: session_latest_user_prompt @ slermes_cli/session_recap.py:_latest_user_prompt */
int session_latest_user_prompt(const json_t *messages, char *out, size_t out_cap) {
    out[0] = '\0';
    if (!messages || messages->type != JSON_ARRAY) return 0;
    size_t n = json_len(messages);
    for (size_t i = n; i > 0; i--) {
        json_t *msg = json_get(messages, i-1);
        if (!msg || msg->type != JSON_OBJECT) continue;
        const json_t *role = json_obj_get(msg, "role");
        if (!role || role->type != JSON_STRING || strcmp(role->str_val, "user") != 0) continue;
        char text[8192];
        session_coerce_text(json_obj_get(msg, "content"), text, sizeof(text));
        /* strip */
        char *s = text;
        while (*s==' '||*s=='\t'||*s=='\r'||*s=='\n') s++;
        size_t l = strlen(s);
        while (l > 0 && (s[l-1]==' '||s[l-1]=='\t'||s[l-1]=='\r'||s[l-1]=='\n')) s[--l]='\0';
        if (l > 0) { strncpy(out, s, out_cap-1); out[out_cap-1]='\0'; return 1; }
    }
    return 0;
}

/* PoP: session_latest_assistant_text @ slermes_cli/session_recap.py:_latest_assistant_text */
int session_latest_assistant_text(const json_t *messages, char *out, size_t out_cap) {
    out[0] = '\0';
    if (!messages || messages->type != JSON_ARRAY) return 0;
    size_t n = json_len(messages);
    for (size_t i = n; i > 0; i--) {
        json_t *msg = json_get(messages, i-1);
        if (!msg || msg->type != JSON_OBJECT) continue;
        const json_t *role = json_obj_get(msg, "role");
        if (!role || role->type != JSON_STRING || strcmp(role->str_val, "assistant") != 0) continue;
        char text[8192];
        session_coerce_text(json_obj_get(msg, "content"), text, sizeof(text));
        char *s = text;
        while (*s==' '||*s=='\t'||*s=='\r'||*s=='\n') s++;
        size_t l = strlen(s);
        while (l > 0 && (s[l-1]==' '||s[l-1]=='\t'||s[l-1]=='\r'||s[l-1]=='\n')) s[--l]='\0';
        if (l > 0) { strncpy(out, s, out_cap-1); out[out_cap-1]='\0'; return 1; }
    }
    return 0;
}

/* PoP: session_recent_window @ slermes_cli/session_recap.py:_recent_window */
json_t *session_recent_window(const json_t *messages, int window) {
    if (!messages || messages->type != JSON_ARRAY) return json_array();
    size_t n = json_len(messages);
    int count = 0;
    size_t cut = 0;
    int found = 0;
    for (size_t i = n; i > 0; i--) {
        json_t *msg = json_get(messages, i-1);
        if (!msg || msg->type != JSON_OBJECT) continue;
        const json_t *role = json_obj_get(msg, "role");
        if (role && role->type == JSON_STRING &&
            (strcmp(role->str_val, "user") == 0 || strcmp(role->str_val, "assistant") == 0)) {
            count++;
            if (count >= window) { cut = i-1; found = 1; break; }
        }
    }
    if (!found) return json_copy(messages);
    json_t *out = json_array();
    for (size_t i = cut; i < n; i++) {
        json_t *msg = json_get(messages, i);
        if (msg) json_append(out, json_copy(msg));
    }
    return out;
}

/* PoP: in @ slermes_cli/session_recap.py:_shortened_path */
/* cwd and home passed in (deterministic, no IO). */
void session_shortened_path(const char *path, const char *cwd, const char *home, char *out, size_t out_cap) {
    if (!path || !*path) { out[0]='\0'; return; }
    /* abspath: if relative, prepend cwd */
    char abs_path[4096];
    if (path[0] == '/') {
        strncpy(abs_path, path, sizeof(abs_path)-1);
    } else {
        snprintf(abs_path, sizeof(abs_path), "%s/%s", cwd ? cwd : "", path);
    }
    abs_path[sizeof(abs_path)-1] = '\0';
    /* expanduser ~ */
    if (strncmp(abs_path, "~/", 2) == 0 && home) {
        char tmp[4096];
        snprintf(tmp, sizeof(tmp), "%s%s", home, abs_path+1);
        strncpy(abs_path, tmp, sizeof(abs_path)-1);
    }
    if (cwd && strcmp(abs_path, cwd) == 0) { strncpy(out, ".", out_cap); return; }
    if (cwd) {
        size_t cl = strlen(cwd);
        if (strncmp(abs_path, cwd, cl) == 0 && abs_path[cl] == '/') {
            strncpy(out, abs_path + cl + 1, out_cap-1);
            out[out_cap-1] = '\0';
            return;
        }
    }
    if (home) {
        size_t hl = strlen(home);
        if (strncmp(abs_path, home, hl) == 0 && abs_path[hl] == '/') {
            snprintf(out, out_cap, "~/%s", abs_path + hl + 1);
            return;
        }
    }
    strncpy(out, abs_path, out_cap-1);
    out[out_cap-1] = '\0';
}

/* PoP: session_truncate @ slermes_cli/session_recap.py:_truncate */
/* Sanitise stored/untrusted text before it reaches a terminal -- C mirror of
 * tools/ansi_strip.py::sanitize_display_text, which _truncate() calls first:
 *   strip ANSI escapes, turn CR into LF (so \r-overwrite spoofing can't hide content), then drop the
 *   remaining control characters, keeping \n and \t.
 * The Python comment is explicit about why: a replayed /resume message must not be able to clear the
 * screen, retitle the window, move the cursor or restyle adjacent UI. The C skipped this entirely. */
static void sr_sanitize(const char *in, char *out, size_t cap) {
    size_t o = 0;
    const unsigned char *p = (const unsigned char *)(in ? in : "");
    while (*p && o + 1 < cap) {
        if (*p == 0x1b) {                          /* ESC */
            if (p[1] == '[') {                     /* CSI ... final 0x40..0x7e */
                p += 2;
                while (*p && !(*p >= 0x40 && *p <= 0x7e)) p++;
                if (*p) p++;
                continue;
            }
            if (p[1] == ']') {                     /* OSC ... BEL or ST */
                p += 2;
                while (*p && *p != 0x07 && !(*p == 0x1b && p[1] == '\\')) p++;
                if (*p == 0x07) p++;
                else if (*p == 0x1b) p += 2;
                continue;
            }
            if (p[1]) { p += 2; continue; }         /* other 2-byte ESC sequence */
            p++;
            continue;
        }
        if (*p == '\r') { out[o++] = '\n'; p++; continue; }
        if (*p < 0x20 && *p != '\n' && *p != '\t') { p++; continue; }
        if (*p == 0x7f) { p++; continue; }
        out[o++] = (char)*p++;
    }
    out[o] = '\0';
}

/* PoP: session_truncate @ slermes_cli/session_recap.py:_truncate
 *
 * Python:
 *     text = " ".join(sanitize_display_text(text).split())
 *     return text if len(text) <= limit else text[: limit - 1].rstrip() + "…"
 *
 * Three defects fixed here, all measured against LIVE Python:
 *   1. NO SANITISATION -- ANSI escapes and control bytes went straight to the terminal, which is the
 *      exact injection sanitize_display_text exists to stop on a /resume recap;
 *   2. TRAILING SPACE -- " ".join(x.split()) trims both ends; the old loop left a trailing space
 *      whenever the input ended in whitespace;
 *   3. BYTE truncation -- Python slices CHARACTERS, so the old byte-based cut split a multi-byte UTF-8
 *      codepoint and emitted invalid UTF-8 for non-ASCII text.
 */
void session_truncate(const char *text, int limit, char *out, size_t out_cap) {
    char sane[8192];
    sr_sanitize(text, sane, sizeof(sane));

    /* collapse runs of whitespace and trim both ends, like " ".join(x.split()) */
    char collapsed[8192];
    size_t o = 0;
    int pending_space = 0;
    for (const char *p = sane; *p; p++) {
        if (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') { pending_space = (o > 0); continue; }
        if (pending_space && o + 1 < sizeof(collapsed)) { collapsed[o++] = ' '; pending_space = 0; }
        if (o + 1 < sizeof(collapsed)) collapsed[o++] = *p;
    }
    collapsed[o] = '\0';

    /* count UTF-8 codepoints, not bytes */
    size_t chars = 0;
    for (size_t i = 0; collapsed[i]; i++)
        if (((unsigned char)collapsed[i] & 0xC0) != 0x80) chars++;

    if ((int)chars <= limit) {
        snprintf(out, out_cap, "%s", collapsed);
        return;
    }

    /* Python: text[:limit-1] -- for limit<=0 that is a negative
     * index (drop chars from the end), NOT a clamp to 1. */
    long keep_l = (limit >= 1)
        ? (long)(limit - 1)
        : (long)chars + (long)limit - 1;
    if (keep_l < 0) keep_l = 0;
    size_t keep = (size_t)keep_l, seen = 0, cut = 0;
    for (; collapsed[cut]; cut++) {
        if (((unsigned char)collapsed[cut] & 0xC0) != 0x80) {
            if (seen == keep) break;
            seen++;
        }
    }
    while (cut > 0 && collapsed[cut - 1] == ' ') cut--;
    if (cut + 4 >= out_cap) cut = out_cap > 4 ? out_cap - 4 : 0;
    memcpy(out, collapsed, cut);
    out[cut] = (char)0xE2; out[cut + 1] = (char)0x80; out[cut + 2] = (char)0xA6;
    out[cut + 3] = '\0';
}

/* PoP: session_summarise_tool_activity @ slermes_cli/session_recap.py:_summarise_tool_activity */
void session_summarise_tool_activity(const json_t *tool_calls, json_t **counts_out, json_t **files_out) {
    *counts_out = json_array();
    *files_out = json_array();
    if (!tool_calls || tool_calls->type != JSON_ARRAY) return;
    /* count + collect files (reverse order) */
    json_t *counter = json_object();
    json_t *files_seen = json_array();
    json_t *files_set = json_object();
    size_t n = json_len(tool_calls);
    for (size_t i = n; i > 0; i--) {
        json_t *tc = json_get(tool_calls, i-1);
        if (!tc || tc->type != JSON_ARRAY || json_len(tc) < 2) continue;
        char name[256] = "";
        json_t *args = NULL;
        /* tc is [name, args] tuple */
        json_t *n = json_get(tc, 0);
        json_t *a = json_get(tc, 1);
        if (n && n->type == JSON_STRING) strncpy(name, n->str_val, sizeof(name)-1);
        if (!a || a->type != JSON_OBJECT) continue;
        (void)args;
        const json_t *existing = json_obj_get(counter, name);
        long cnt = existing ? (existing->type == JSON_NUMBER ? (long)existing->num_val : 0) : 0;
        cnt++;
        json_set(counter, name, json_number((double)cnt));
        /* file edit tools */
        const char *arg_key = NULL;
        if (strcmp(name, "write_file") == 0) arg_key = "path";
        else if (strcmp(name, "patch") == 0) arg_key = "path";
        else if (strcmp(name, "read_file") == 0) arg_key = "path";
        else if (strcmp(name, "skill_manage") == 0) arg_key = "file_path";
        else if (strcmp(name, "skill_view") == 0) arg_key = "file_path";
        if (arg_key) {
            const json_t *path = json_obj_get(a, arg_key);
            if (path && path->type == JSON_STRING && path->str_val && path->str_val[0]) {
                if (!json_obj_get(files_set, path->str_val)) {
                    json_set(files_set, path->str_val, json_bool(1));
                    char shortened[4096];
                    session_shortened_path(path->str_val, NULL, getenv("HOME"), shortened, sizeof(shortened));
                    json_append(files_seen, json_string(shortened));
                }
            }
        }
    }
    json_free(files_set);
    /* sort counts by (-count, name) */
    /* simple insertion sort */
    /* sort counts by (-count, name) */
    /* build array of (name, count) */
    char names[256][256];
    long counts[256];
    size_t ci = 0;
    for (size_t i = 0; i < counter->c.count && ci < 256; i++) {
        slermes_strlcpy(names[ci], counter->c.keys[i], 255);
        names[ci][255] = '\0';
        counts[ci] = counter->c.items[i]->type == JSON_NUMBER ? (long)counter->c.items[i]->num_val : 0;
        ci++;
    }
    for (size_t i = 0; i < ci; i++) {
        for (size_t j = i+1; j < ci; j++) {
            if (counts[j] > counts[i] || (counts[j] == counts[i] && strcmp(names[j], names[i]) < 0)) {
                long tc = counts[i]; counts[i] = counts[j]; counts[j] = tc;
                char tn[256]; strcpy(tn, names[i]); strcpy(names[i], names[j]); strcpy(names[j], tn);
            }
        }
    }
    for (size_t i = 0; i < ci; i++) {
        json_t *pair = json_array();
        json_append(pair, json_string(names[i]));
        json_append(pair, json_number((double)counts[i]));
        json_append(*counts_out, pair);
    }
    *files_out = files_seen;
    json_free(counter);
}

/* PoP: session_build_recap @ slermes_cli/session_recap.py:build_recap */
char *session_build_recap(const json_t *messages, const char *session_title,
                           const char *session_id, const char *platform) {
    (void)platform;
    char *lines[64];
    int nlines = 0;

    /* header */
    char header[512];
    if (session_title && session_title[0]) {
        snprintf(header, sizeof(header), "Session recap — %s", session_title);
    } else if (session_id && session_id[0]) {
        char short_id[9];
        slermes_strlcpy(short_id, session_id, 8);
        short_id[8] = '\0';
        snprintf(header, sizeof(header), "Session recap — %s", short_id);
    } else {
        strcpy(header, "Session recap");
    }
    lines[nlines++] = strdup(header);

    if (!messages || messages->type != JSON_ARRAY || json_len(messages) == 0) {
        lines[nlines++] = strdup("  (nothing to recap — no messages yet)");
        goto done;
    }

    int users, assistants, tool_msgs;
    session_count_visible_turns(messages, &users, &assistants, &tool_msgs);
    json_t *window = session_recent_window(messages, 20);
    int win_users, win_assistants, _;
    session_count_visible_turns(window, &win_users, &win_assistants, &_);

    char scope[256];
    snprintf(scope, sizeof(scope), "  Recent: %d user turn%s / %d assistant repl%s",
             win_users, win_users != 1 ? "s" : "",
             win_assistants, win_assistants != 1 ? "ies" : "y");
    if (users != win_users || assistants != win_assistants) {
        char tmp[256];
        snprintf(tmp, sizeof(tmp), " (of %d/%d total)", users, assistants);
        strcat(scope, tmp);
    }
    {
        char tmp[256];
        snprintf(tmp, sizeof(tmp), ", %d tool result%s", tool_msgs, tool_msgs != 1 ? "s" : "");
        strcat(scope, tmp);
    }
    lines[nlines++] = strdup(scope);

    /* tool calls */
    json_t *tool_calls = json_array();
    size_t wn = json_len(window);
    for (size_t i = 0; i < wn; i++) {
        json_t *msg = json_get(window, i);
        if (!msg || msg->type != JSON_OBJECT) continue;
        const json_t *role = json_obj_get(msg, "role");
        if (!role || role->type != JSON_STRING || strcmp(role->str_val, "assistant") != 0) continue;
        const json_t *tcs = json_obj_get(msg, "tool_calls");
        if (!tcs || tcs->type != JSON_ARRAY) continue;
        size_t tn = json_len(tcs);
        for (size_t j = 0; j < tn; j++) {
            char name[256] = "";
            json_t *args = NULL;
            session_tool_call_name_and_args(json_get(tcs, j), name, sizeof(name), &args);
            if (name[0]) {
                json_t *pair = json_array();
                json_append(pair, json_string(name));
                json_append(pair, args);
                json_append(tool_calls, pair);
            } else if (args) {
                json_free(args);
            }
        }
    }

    json_t *counts = NULL, *files = NULL;
    session_summarise_tool_activity(tool_calls, &counts, &files);

    if (json_len(counts) > 0) {
        char tools_line[1024] = "  Tools used: ";
        size_t off = strlen(tools_line);
        size_t cn = json_len(counts);
        for (size_t i = 0; i < cn && i < 5; i++) {
            json_t *pair = json_get(counts, i);
            const char *name = json_get(pair, 0)->str_val;
            long cnt = (long)json_get(pair, 1)->num_val;
            int w = snprintf(tools_line + off, sizeof(tools_line) - off, "%s×%ld", name, cnt);
            off += w;
            if (i < 4 && i < cn - 1) { tools_line[off++] = ','; tools_line[off++] = ' '; }
        }
        if (cn > 5) {
            int w = snprintf(tools_line + off, sizeof(tools_line) - off, " (+%zu more)", cn - 5);
            off += w;
        }
        lines[nlines++] = strdup(tools_line);
    }

    if (json_len(files) > 0) {
        char files_line[1024] = "  Files touched: ";
        size_t off = strlen(files_line);
        size_t fn = json_len(files);
        for (size_t i = 0; i < fn && i < 5; i++) {
            const char *f = json_get(files, i)->str_val;
            int w = snprintf(files_line + off, sizeof(files_line) - off, "%s", f);
            off += w;
            if (i < 4 && i < fn - 1) { files_line[off++] = ','; files_line[off++] = ' '; }
        }
        if (fn > 5) {
            int w = snprintf(files_line + off, sizeof(files_line) - off, " (+%zu more)", fn - 5);
            off += w;
        }
        lines[nlines++] = strdup(files_line);
    }

    char latest_user[256];
    if (session_latest_user_prompt(window, latest_user, sizeof(latest_user))) {
        char truncated[256];
        session_truncate(latest_user, 140, truncated, sizeof(truncated));
        char line[512];
        snprintf(line, sizeof(line), "  Last ask: %s", truncated);
        lines[nlines++] = strdup(line);
    }

    char latest_reply[256];
    if (session_latest_assistant_text(window, latest_reply, sizeof(latest_reply))) {
        char truncated[256];
        session_truncate(latest_reply, 200, truncated, sizeof(truncated));
        char line[512];
        snprintf(line, sizeof(line), "  Last reply: %s", truncated);
        lines[nlines++] = strdup(line);
    }

    if (nlines == 2) {
        lines[nlines++] = strdup("  (no assistant activity yet in this window)");
    }

    json_free(window);
    json_free(tool_calls);
    json_free(counts);
    json_free(files);

done:
    /* join with \n */
    size_t total = 1;
    for (int i = 0; i < nlines; i++) total += strlen(lines[i]) + 1;
    char *result = malloc(total);
    result[0] = '\0';
    for (int i = 0; i < nlines; i++) {
        if (i > 0) strcat(result, "\n");
        strcat(result, lines[i]);
        free(lines[i]);
    }
    return result;
}


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_session_recap_u_iter_assistant_tool_calls @ slermes_cli/session_recap.py:_iter_assistant_tool_calls */
int slermes_cli_session_recap_u_iter_assistant_tool_calls(const char *arg) {
    /* Python: yield (name, args) for assistant tool_calls. Arg = messages
     * JSON. */
    if (!arg || !*arg) { printf("\n"); return 0; }
    json_t *msgs = json_parse(arg, NULL);
    if (!msgs || !json_is_array(msgs)) {
        if (msgs) json_free(msgs);
        printf("\n");
        return 0;
    }
    size_t n = json_array_size(msgs);
    int first = 1;
    for (size_t i = 0; i < n; i++) {
        json_t *m = json_array_get(msgs, i);
        if (!m || !json_is_object(m)) continue;
        const char *role = json_get_str(m, "role", "");
        if (strcmp(role, "assistant") != 0) continue;
        json_t *tcs = json_obj_get(m, "tool_calls");
        if (!tcs || !json_is_array(tcs)) continue;
        size_t tn = json_array_size(tcs);
        for (size_t j = 0; j < tn; j++) {
            json_t *tc = json_array_get(tcs, j);
            if (!tc || !json_is_object(tc)) continue;
            json_t *fn = json_obj_get(tc, "function");
            const char *name = "";
            const char *args = "";
            if (fn && json_is_object(fn)) {
                name = json_get_str(fn, "name", "");
                args = json_get_str(fn, "arguments", "");
            }
            if (!name[0]) name = json_get_str(tc, "name", "");
            if (!name[0]) continue;
            if (!first) printf("\n");
            printf("%s\t%s", name, args);
            first = 0;
        }
    }
    printf("\n");
    json_free(msgs);
    return 0;
}

/* PoP: sr_iter_tool_calls_json @ slermes_cli/session_recap.py:_iter_assistant_tool_calls */
/* fx = {"messages": [...]} → "name:argsdumps;name:argsdumps" (args JSON-compact via dumps twin) */
char *sr_iter_tool_calls_json(const json_t *fx) {
    const json_t *msgs = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "messages") : NULL;
    char *out = NULL;
    size_t len = 0, cap = 0;
    if (!msgs || msgs->type != JSON_ARRAY) return strdup("");
    for (size_t mi = 0; mi < msgs->c.count; mi++) {
        const json_t *msg = msgs->c.items[mi];
        if (!msg || msg->type != JSON_OBJECT) continue;
        const json_t *role = json_obj_get(msg, "role");
        if (!(role && role->type == JSON_STRING && role->str_val &&
              strcmp(role->str_val, "assistant") == 0)) continue;
        const json_t *tcs = json_obj_get(msg, "tool_calls");
        if (!tcs || tcs->type == JSON_NULL) continue;
        if (tcs->type != JSON_ARRAY) continue;
        for (size_t ti = 0; ti < tcs->c.count; ti++) {
            const json_t *tc = tcs->c.items[ti];
            if (!tc || tc->type != JSON_OBJECT) continue;
            const json_t *fn = json_obj_get(tc, "function");
            if (!fn || fn->type != JSON_OBJECT) continue;
            const json_t *nm = json_obj_get(fn, "name");
            char namebuf[512];
            const char *name = "";
            if (nm && nm->type == JSON_STRING && nm->str_val && nm->str_val[0]) name = nm->str_val;
            else if (nm && nm->type == JSON_NUMBER) { snprintf(namebuf, sizeof(namebuf), "%.17g", nm->num_val); name = namebuf; }
            else if (nm && nm->type == JSON_BOOL) name = nm->bool_val ? "True" : "False";
            if (!*name) continue;
            const json_t *raw_args = json_obj_get(fn, "arguments");
            const json_t *args = NULL;
            json_t *parsed = NULL;
            char *args_str = NULL;
            if (raw_args && raw_args->type == JSON_STRING && raw_args->str_val && raw_args->str_val[0]) {
                char *e = NULL;
                parsed = json_parse(raw_args->str_val, &e);
                free(e);
                if (parsed && parsed->type == JSON_OBJECT && parsed != raw_args) args = parsed;
            } else if (raw_args && raw_args->type == JSON_OBJECT) {
                args = raw_args;
            }
            if (args) {
                char *d = json_dumps_default(args);
                args_str = d;
            } else {
                args_str = strdup("{}");
            }
            size_t need = strlen(name) + 1 + strlen(args_str) + 2;
            if (len + need + 1 > cap) { cap = (len + need + 1) * 2 + 64; out = (char *)realloc(out, cap); }
            if (len) out[len++] = ';';
            size_t nl = strlen(name);
            memcpy(out + len, name, nl); len += nl;
            out[len++] = ':';
            size_t al = strlen(args_str);
            memcpy(out + len, args_str, al); len += al;
            out[len] = '\0';
            free(args_str);
            if (parsed) json_free(parsed);
        }
    }
    return out ? out : strdup("");
}

/* ── Fixture-shaped session-recap ports (batch 36) ─────────────────── */

/* PoP: sr36_coerce_text_json @ slermes_cli/session_recap.py:_coerce_text */
/* fx = {"value": any} */
char *sr36_coerce_text_json(const json_t *fx) {
    const json_t *v = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "value") : NULL;
    if (!v || v->type == JSON_NULL) return strdup("");
    if (v->type == JSON_STRING) return strdup(v->str_val ? v->str_val : "");
    if (v->type != JSON_ARRAY) {
        if (v->type == JSON_NUMBER) {
            char buf[64];
            if (v->num_val == (double)(long long)v->num_val)
                snprintf(buf, sizeof(buf), "%lld", (long long)v->num_val);
            else
                snprintf(buf, sizeof(buf), "%.17g", v->num_val);
            return strdup(buf);
        }
        if (v->type == JSON_BOOL) return strdup(v->bool_val ? "True" : "False");
        return strdup("");
    }
    size_t cap = 4096, len = 0;
    char *out = malloc(cap);
    out[0] = '\0';
    bool first = true;
    for (size_t i = 0; i < v->c.count; i++) {
        const json_t *b = v->c.items[i];
        const char *text = NULL;
        bool is_str_block = false;
        if (b && b->type == JSON_STRING) { text = b->str_val; is_str_block = true; }
        else if (b && b->type == JSON_OBJECT) {
            const json_t *tv = json_obj_get(b, "text");
            if (tv && tv->type == JSON_STRING) text = tv->str_val;
        }
        if (text && (text[0] || is_str_block)) {
            size_t l = strlen(text);
            if (len + l + 2 > cap) { cap = (len + l + 2) * 2 + 64; out = (char *)realloc(out, cap); }
            if (!first) out[len++] = '\n';
            first = false;
            memcpy(out + len, text, l);
            len += l;
            out[len] = '\0';
        }
    }
    return out;
}

/* PoP: sr36_count_visible_turns_json @ slermes_cli/session_recap.py:_count_visible_turns */
/* fx = {"messages": [any]} → "user|assistant|tool" */
char *sr36_count_visible_turns_json(const json_t *fx) {
    const json_t *msgs = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "messages") : NULL;
    long long u = 0, a = 0, t = 0;
    if (msgs && msgs->type == JSON_ARRAY) {
        for (size_t i = 0; i < msgs->c.count; i++) {
            const json_t *m = msgs->c.items[i];
            if (!m || m->type != JSON_OBJECT) continue;
            const json_t *rv = json_obj_get(m, "role");
            const char *role = (rv && rv->type == JSON_STRING && rv->str_val) ? rv->str_val : NULL;
            if (role && strcmp(role, "user") == 0) u++;
            else if (role && strcmp(role, "assistant") == 0) a++;
            else if (role && strcmp(role, "tool") == 0) t++;
        }
    }
    char *out = NULL;
    asprintf(&out, "%lld|%lld|%lld", u, a, t);
    return out;
}
