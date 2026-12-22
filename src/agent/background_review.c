/*
 * background_review.c — Port of Python agent/background_review.py
 *
 * Python API -> C implementation mapping:
 *   background_review() / review_conversation()
 *       -> llm_background_review() in llm_client.c (declared in slermes_agent.h:159)
 *   summarize_background_review_actions()
 *       -> summarize_background_review_actions() in slermes_agent.h:167
 *
 * All ported functions already exist with their proper C names in
 * llm_client.c / slermes_agent.h. This file is name-parity only.
 * Background review is called from run_conversation in conversation_loop.c
 * when state->enable_background_review is true.
 *
 * Key signatures in slermes_agent.h:
 *   char *llm_background_review(llm_config_t *cfg, const char *tool_name,
 *                               const char *tool_args, const char *tool_result);
 *   char *summarize_background_review_actions(const char *review_messages_json,
 *                                             const char *prior_snapshot_json);
 */

#include "slermes_agent.h"
#include "slermes_json.h"
#include <string.h>
#include <stdlib.h>

/* PoP: bg_review_msg_text @ agent/background_review.py:_msg_text */
char *bg_review_msg_text(const char *msg_json)
{
    if (!msg_json || !*msg_json) return strdup("");

    json_t *root = json_parse(msg_json, NULL);
    if (!root) return strdup("");

    json_t *content = json_object_get(root, "content");
    if (!content) {
        json_free(root);
        return strdup("");
    }

    char *result = NULL;
    if (content->type == JSON_STRING) {
        const char *text = json_node_get_string(content);
        if (text) {
            /* Python: c.strip() -- all six whitespace characters, not just four. */
            while (*text == 32 || *text == 9 || *text == 10 || *text == 13 || *text == 12 || *text == 11) text++;
            size_t len = strlen(text);
            while (len > 0 && (text[len-1] == 32 || text[len-1] == 9 || text[len-1] == 10 ||
                               text[len-1] == 13 || text[len-1] == 12 || text[len-1] == 11)) len--;
            result = strndup(text, len);
        }
    } else if (content->type == JSON_ARRAY) {
        size_t total = 0;
        size_t cap = 256;
        result = malloc(cap);
        if (result) result[0] = '\0';

        size_t idx = 0;
        json_t *item;
        while (result && (item = json_array_get(content, idx++)) != NULL) {
            json_t *text_node = json_object_get(item, "text");
            if (text_node && text_node->type == JSON_STRING) {
                const char *part = json_node_get_string(text_node);
                if (part) {
                    size_t plen = strlen(part);
                    if (total + plen + 2 > cap) {
                        cap = (total + plen + 2) * 2;
                        char *tmp = realloc(result, cap);
                        if (!tmp) { free(result); result = NULL; break; }
                        result = tmp;
                    }
                    if (total > 0) { result[total++] = ' '; }
                    memcpy(result + total, part, plen);
                    total += plen;
                    result[total] = '\0';
                }
            }
        }
        /* Python strips the JOINED string (c.strip() on the str branch), so a leading/trailing
         * space in the last block must not survive: [{"text":"  a  "}] is "a", not "  a  ". */
        if (result) {
            char *b = result;
            while (*b == 32 || *b == 9 || *b == 10 || *b == 13 || *b == 12 || *b == 11) b++;
            size_t L = strlen(b);
            while (L > 0 && (b[L-1] == 32 || b[L-1] == 9 || b[L-1] == 10 ||
                             b[L-1] == 13 || b[L-1] == 12 || b[L-1] == 11)) L--;
            if (b != result) memmove(result, b, L);
            result[L] = '\0';
        }
    }

    json_free(root);
    if (!result) return strdup("");
    return result;
}

/* PoP: bg_review_digest_history @ agent/background_review.py:_digest_history */
char *bg_review_digest_history(const char *messages_json, int tail)
{
    if (!messages_json || !*messages_json) return strdup("[]");

    json_t *msgs = json_parse(messages_json, NULL);
    if (!msgs || msgs->type != JSON_ARRAY) {
        if (msgs) json_free(msgs);
        return strdup("[]");
    }

    /* Count elements */
    size_t count = 0;
    while (json_array_get(msgs, count) != NULL) count++;

    if (count <= (size_t)tail || tail <= 0) {
        char *result = json_serialize(msgs);
        json_free(msgs);
        return result ? result : strdup("[]");
    }

    size_t keep_start = count - (size_t)tail;
    json_t *keep = json_array();
    if (!keep) { json_free(msgs); return strdup("[]"); }

    for (size_t i = keep_start; i < count; i++) {
        json_t *msg = json_array_get(msgs, i);
        if (msg) json_array_append(keep, json_copy(msg));
    }

    /* Check if first kept message is tool role — if so, expand window */
    json_t *first = json_array_get(keep, 0);
    if (first) {
        json_t *role = json_object_get(first, "role");
        if (role && role->type == JSON_STRING) {
            const char *r = json_node_get_string(role);
            if (r && strcmp(r, "tool") == 0 && keep_start > 0) {
                keep_start--;
                json_free(keep);
                keep = json_array();
                if (!keep) { json_free(msgs); return strdup("[]"); }
                for (size_t i = keep_start; i < count; i++) {
                    json_t *msg = json_array_get(msgs, i);
                    if (msg) json_array_append(keep, json_copy(msg));
                }
            }
        }
    }

    char *result = json_serialize(keep);
    json_free(keep);
    json_free(msgs);
    return result ? result : strdup("[]");
}

/* === merged from port_agent_background_review.c === */
/*
 * port_agent_background_review.c — Port of Python agent/background_review.py
 *
 * Background memory/skill review — fork the agent to evaluate the turn.
 * Uses slermes_json.h compat macros (maps old API to libjson).
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>

/* Port of Python: _msg_text */
const char *msg_text(const json_t *m) {
    if (!m) return "";

    json_t *content = json_object_get(m, "content");
    if (!content) return "";

    if (json_node_is_string(content)) {
        const char *str = json_node_get_string(content);
        if (!str) return "";

        /* Simple trim - strip leading/trailing whitespace */
        while (*str && isspace(*str)) str++;
        if (!*str) return "";

        /* Find end */
        const char *end = str + strlen(str) - 1;
        while (end > str && isspace(*end)) end--;

        /* Return trimmed string */
        static char trimmed[4096];
        size_t len = (size_t)(end - str + 1);
        if (len >= sizeof(trimmed)) len = sizeof(trimmed) - 1;
        memcpy(trimmed, str, len);
        trimmed[len] = '\0';
        return trimmed;
    }

    if (json_node_is_array(content)) {
        /* Python: " ".join(b.get("text", "") for b in c if isinstance(b, dict))
         * then .strip() on the joined string. Every dict block contributes
         * a segment (missing/non-string text -> ""), so separators appear
         * even for empty segments; only the ends are stripped. This port
         * previously skipped empty texts and returned the join untrimmed. */
        static char buffer[4096];
        size_t pos = 0;
        size_t len = json_array_count(content);
        int first = 1;
        for (size_t i = 0; i < len; i++) {
            json_t *item = json_array_get(content, i);
            if (!item || !json_node_is_object(item)) continue;
            const char *t = "";
            json_t *text = json_object_get(item, "text");
            if (json_node_is_string(text)) {
                const char *s = json_node_get_string(text);
                if (s) t = s;
            }
            if (!first && pos + 1 < sizeof(buffer) - 1) buffer[pos++] = ' ';
            first = 0;
            size_t copy_len = strlen(t);
            if (pos + copy_len >= sizeof(buffer) - 1)
                copy_len = sizeof(buffer) - 1 - pos;
            memcpy(buffer + pos, t, copy_len);
            pos += copy_len;
        }
        buffer[pos] = '\0';
        while (pos > 0 && isspace((unsigned char)buffer[pos - 1])) buffer[--pos] = '\0';
        char *start = buffer;
        while (*start && isspace((unsigned char)*start)) start++;
        if (start != buffer) memmove(buffer, start, strlen(start) + 1);
        return buffer;
    }

    return "";
}

/* Port of Python: _digest_history */
json_t *digest_history(const json_t *messages_snapshot, int tail) {
    if (!messages_snapshot || !json_node_is_array(messages_snapshot)) {
        return json_array();
    }

    size_t total = json_array_count(messages_snapshot);
    if ((size_t)tail >= total) {
        return json_copy(messages_snapshot);
    }

    /* Keep the last 'tail' messages */
    size_t keep_start = total - tail;
    json_t *keep = json_array();
    for (size_t i = keep_start; i < total; i++) {
        json_t *msg = json_array_get(messages_snapshot, i);
        json_array_append(keep, json_copy(msg));
    }

    /* Ensure we don't start with tool messages */
    while (json_array_count(keep) > 0) {
        json_t *first = json_array_get(keep, 0);
        json_t *role = json_object_get(first, "role");
        if (json_node_is_string(role)) {
            const char *rstr = json_node_get_string(role);
            if (rstr && strcmp(rstr, "tool") == 0) {
                tail++;
                if (tail >= (int)total) {
                    json_free(keep);
                    return json_copy(messages_snapshot);
                }
                keep_start = total - tail;
                json_free(keep);
                keep = json_array();
                for (size_t i = keep_start; i < total; i++) {
                    json_t *msg = json_array_get(messages_snapshot, i);
                    json_array_append(keep, json_copy(msg));
                }
            } else {
                break;
            }
        } else {
            break;
        }
    }

    /* Build digest from older messages */
    size_t old_count = keep_start;
    json_t *lines = json_array();
    for (size_t i = 0; i < old_count; i++) {
        json_t *m = json_array_get(messages_snapshot, i);
        if (!m || !json_node_is_object(m)) continue;

        json_t *role = json_object_get(m, "role");
        if (!json_node_is_string(role)) continue;

        const char *role_str = json_node_get_string(role);
        const char *raw_text = msg_text(m);
        if (!raw_text) raw_text = "";
        /* Python: text = _msg_text(m).replace(newline, " ") -- the
         * replacement happens before the 300/200-char slices and
         * applies per line, not to the joined digest. */
        char textbuf[1024];
        size_t tlen = strlen(raw_text);
        if (tlen >= sizeof(textbuf)) tlen = sizeof(textbuf) - 1;
        for (size_t k = 0; k < tlen; k++)
            textbuf[k] = raw_text[k] == 10 ? ' ' : raw_text[k];
        textbuf[tlen] = '\0';
        const char *text = textbuf;

        char buffer[512];
        if (strcmp(role_str, "user") == 0) {
            if (*text) {
                snprintf(buffer, sizeof(buffer), "USER: %.300s", text);
                json_array_append(lines, json_string(buffer));
            }
        } else if (strcmp(role_str, "assistant") == 0) {
            json_t *tool_calls = json_object_get(m, "tool_calls");
            if (tool_calls && json_node_is_array(tool_calls) && json_array_count(tool_calls) > 0) {
                /* Python names: (tc.function or {}).get("name", "?") per
                 * dict tool call -- a missing function/name reads "?",
                 * and the tools line is emitted even with empty text. */
                char tools_buffer[1024];
                size_t tpos = 0;
                size_t tc_len = json_array_count(tool_calls);
                int first_name = 1;
                for (size_t j = 0; j < tc_len; j++) {
                    json_t *tc = json_array_get(tool_calls, j);
                    if (!tc || !json_node_is_object(tc)) continue;
                    const char *n = "?";
                    json_t *func = json_object_get(tc, "function");
                    if (func && json_node_is_object(func)) {
                        json_t *name = json_object_get(func, "name");
                        if (json_node_is_string(name)) {
                            const char *s = json_node_get_string(name);
                            if (s) n = s;
                        }
                    }
                    if (!first_name && tpos + 2 < sizeof(tools_buffer)) {
                        tools_buffer[tpos++] = ',';
                        tools_buffer[tpos++] = ' ';
                    }
                    first_name = 0;
                    size_t nlen = strlen(n);
                    if (tpos + nlen >= sizeof(tools_buffer) - 1)
                        nlen = sizeof(tools_buffer) - 1 - tpos;
                    memcpy(tools_buffer + tpos, n, nlen);
                    tpos += nlen;
                }
                tools_buffer[tpos] = '\0';
                snprintf(buffer, sizeof(buffer), "ASSISTANT[tools: %s]", tools_buffer);
                json_array_append(lines, json_string(buffer));
            }
            if (*text) {
                snprintf(buffer, sizeof(buffer), "ASSISTANT: %.200s", text);
                json_array_append(lines, json_string(buffer));
            }
        }
    }

    /* Build digest message — serialize lines into a single newline-separated string */
    char digest_content[4096];
    size_t dpos = 0;
    size_t lcount = json_array_count(lines);
    for (size_t i = 0; i < lcount && dpos < sizeof(digest_content) - 2; i++) {
        json_t *line = json_array_get(lines, i);
        if (json_node_is_string(line)) {
            const char *s = json_node_get_string(line);
            if (s) {
                size_t slen = strlen(s);
                if (dpos + slen + 2 > sizeof(digest_content) - 1)
                    slen = sizeof(digest_content) - 1 - dpos - 2;
                memcpy(digest_content + dpos, s, slen);
                dpos += slen;
            }
        }
        if (dpos < sizeof(digest_content) - 2)
            digest_content[dpos++] = '\n';
    }
    digest_content[dpos] = '\0';

    json_t *digest = json_object();
    json_object_set(digest, "role", json_string("user"));

    char content_buf[4096];
    snprintf(content_buf, sizeof(content_buf),
             "[Earlier conversation digest — older turns summarised to bound the "
             "review's cold-write cost on the routed aux model. Recent turns "
             "follow verbatim below.]\n%s",
             dpos > 0 ? digest_content : "");
    json_object_set(digest, "content", json_string(content_buf));

    /* Combine digest + kept messages */
    json_t *result = json_array();
    json_array_append(result, digest);
    size_t kcount = json_array_count(keep);
    for (size_t i = 0; i < kcount; i++) {
        json_array_append(result, json_copy(json_array_get(keep, i)));
    }

    json_free(keep);
    json_free(lines);

    return result;
}

/* Review prompts */
const char *memory_review_prompt =
    "Review the conversation above and consider saving to memory if appropriate.\n\n"
    "Focus on:\n"
    "1. Has the user revealed things about themselves — their persona, desires, "
    "preferences, or personal details worth remembering?\n"
    "2. Has the user expressed expectations about how you should behave, their work "
    "style, or ways they want you to operate?\n\n"
    "If something stands out, save it using the memory tool. "
    "If nothing is worth saving, just say 'Nothing to save.' and stop.";

const char *skill_review_prompt =
    "Review the conversation above and update the skill library. Be "
    "ACTIVE — most sessions produce at least one skill update, even if "
    "small. A pass that does nothing is a missed learning opportunity, "
    "not a neutral outcome.\n\n"
    "Target shape of the library: CLASS-LEVEL skills, each with a rich "
    "SKILL.md and a `references/` directory for session-specific detail. "
    "Not a long flat list of narrow one-session-one-skill entries.";

const char *resolve_review_runtime(const json_t *parent_runtime, const json_t *config) {
    static char result[4096];
    (void)config;
    if (parent_runtime) {
        char *serialized = json_serialize(parent_runtime);
        if (serialized) {
            size_t slen = strlen(serialized);
            if (slen >= sizeof(result)) slen = sizeof(result) - 1;
            memcpy(result, serialized, slen);
            result[slen] = '\0';
            json_free((json_t *)serialized);
        } else {
            result[0] = '\0';
        }
        return result;
    }
    return "{}";
}
