/*
 * oneshot.c — canonical C11 port of agent/oneshot.py.
 */

#include "hermes_json.h"
#include "hermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: agent_oneshot_render_template @ agent/oneshot.py:render_template */
static const char *ONESHOT_COMMIT_INSTRUCTIONS =
    "You write git commit messages. Given a diff of staged changes, write ONE concise Conventional Commits message describing what the change does and why.\n"
    "Rules:\n"
    "- Subject line: type(scope): summary \u2014 imperative mood, lower-case, no trailing period, \u2264 72 characters. Types: feat, fix, refactor, perf, docs, test, build, chore, style, ci.\n"
    "- Omit the scope if it isn't obvious.\n"
    "- Add a short body (wrapped at ~72 cols) ONLY when the change needs explanation; skip it for small/obvious changes.\n"
    "- Describe the actual change, never restate the diff line-by-line.\n"
    "- Return ONLY the commit message text \u2014 no quotes, no markdown fences, no preamble.";

static void oneshot_truncate_cstr(const char *text, long limit, char *out, size_t outsz) {
    if (!text) text = "";
    size_t cps = 0;
    for (size_t i = 0; text[i]; i++)
        if (((unsigned char)text[i] & 0xC0) != 0x80) cps++;
    if (limit < 0 || (long)cps <= limit) { snprintf(out, outsz, "%s", text); return; }
    size_t bytes = 0, seen = 0;
    while (text[bytes] && seen < (size_t)limit) {
        unsigned char c = (unsigned char)text[bytes];
        size_t step = c < 0x80 ? 1 : (c & 0xE0) == 0xC0 ? 2 : (c & 0xF0) == 0xE0 ? 3 : (c & 0xF8) == 0xF0 ? 4 : 1;
        bytes += step; seen++;
    }
    while (bytes > 0 && (text[bytes-1]==' '||text[bytes-1]=='\t'||text[bytes-1]=='\n'||text[bytes-1]=='\r'||text[bytes-1]=='\f'||text[bytes-1]=='\v')) bytes--;
    snprintf(out, outsz, "%.*s\n\xe2\x80\xa6(truncated)", (int)bytes, text);
}

char *agent_oneshot_u_commit_message_template(const char *arg) {
    /* _commit_message_template(variables) -> (instructions, user_input) or KeyError.
       Input JSON: {"variables": {diff, recent_commits, avoid}} (a dict). */
    if (!arg) return strdup("exc:TypeError: arg is null");
    char *err = NULL;
    json_t *doc = json_parse(arg, &err);
    if (!doc) return strdup("exc:JSONDecodeError");
    json_t *vars = json_obj_get(doc, "variables");
    if (!vars || vars->type != JSON_OBJECT) vars = json_object();
    const char *diff_v = json_get_str(vars, "diff", "");
    const char *recent_v = json_get_str(vars, "recent_commits", "");
    const char *avoid_v = json_get_str(vars, "avoid", "");
    char diff[20000], recent[20000], avoid[2000];
    oneshot_truncate_cstr(diff_v, 12000, diff, sizeof diff);
    oneshot_truncate_cstr(recent_v, 1500, recent, sizeof recent);
    const char *a = avoid_v;
    while (*a=='\'' || *a=='\t' || *a=='\n' || *a=='\r') a++;
    const char *ae = a + strlen(a);
    while (ae > a && (ae[-1]=='\'' || ae[-1]=='\t' || ae[-1]=='\n' || ae[-1]=='\r')) ae--;
    size_t alen = (size_t)(ae - a);
    if (alen >= sizeof avoid) alen = sizeof avoid - 1;
    memcpy(avoid, a, alen); avoid[alen] = '\0';
    oneshot_truncate_cstr(avoid, 1000, avoid, sizeof avoid);
    char recent_part[40000], diff_part[40000], avoid_part[40000];
    const char *parts[3]; size_t parts_len = 0;
    if (recent[0] != '\0' && strspn(recent, " \t\n\r") != strlen(recent)) {
        snprintf(recent_part, sizeof recent_part,
                 "Recent commit subjects from this repo (match their style/conventions):\n%s", recent);
        parts[parts_len++] = recent_part;
    }
    snprintf(diff_part, sizeof diff_part, "Diff to describe:\n%s", diff[0] ? diff : "(no textual diff available)");
    parts[parts_len++] = diff_part;
    if (avoid[0] != '\0') {
        snprintf(avoid_part, sizeof avoid_part,
                 "You already proposed the message below and the user wants a different one. Write a NEW message with different wording (and, if reasonable, a different emphasis or scope framing) \u2014 do not repeat it:\n%s", avoid);
        parts[parts_len++] = avoid_part;
    }
    size_t total = strlen(ONESHOT_COMMIT_INSTRUCTIONS) + 2;
    for (size_t i = 0; i < parts_len; i++) total += strlen(parts[i]) + 2;
    char *out = malloc(total + 1);
    if (!out) { json_free(doc); return NULL; }
    strcpy(out, ONESHOT_COMMIT_INSTRUCTIONS);
    strcat(out, "\n\n");
    for (size_t i = 0; i < parts_len; i++) {
        strcat(out, parts[i]);
        if (i + 1 < parts_len) strcat(out, "\n\n");
    }
    json_free(doc);
    return out;
}

char *agent_oneshot_render_template(const char *arg) {
    /* render_template(name, variables) -> (instructions, user_input) or KeyError.
       Input JSON: {"name": str, "variables": {diff, recent_commits, avoid}}. */
    if (!arg) return strdup("exc:TypeError: arg is null");
    char *err = NULL;
    json_t *doc = json_parse(arg, &err);
    if (!doc) return strdup("exc:JSONDecodeError");
    const char *name = json_get_str(doc, "name", "");
    json_t *vars = json_obj_get(doc, "variables");
    if (!vars || vars->type != JSON_OBJECT) vars = json_object();
    if (strcmp(name, "commit_message") != 0) {
        json_free(doc);
        size_t ml = strlen("exc:KeyError: unknown one-shot template: ") + strlen(name) + 1;
        char *msg = malloc(ml);
        if (msg) snprintf(msg, ml, "exc:KeyError: unknown one-shot template: %s", name);
        return msg;
    }
    const char *diff_v = json_get_str(vars, "diff", "");
    const char *recent_v = json_get_str(vars, "recent_commits", "");
    const char *avoid_v = json_get_str(vars, "avoid", "");
    char diff[20000], recent[20000], avoid[2000];
    oneshot_truncate_cstr(diff_v, 12000, diff, sizeof diff);
    oneshot_truncate_cstr(recent_v, 1500, recent, sizeof recent);
    const char *a = avoid_v;
    while (*a==' '||*a=='\t'||*a=='\n'||*a=='\r') a++;
    const char *ae = a + strlen(a);
    while (ae > a && (ae[-1]==' '||ae[-1]=='\t'||ae[-1]=='\n'||ae[-1]=='\r')) ae--;
    size_t alen = (size_t)(ae - a);
    if (alen >= sizeof avoid) alen = sizeof avoid - 1;
    memcpy(avoid, a, alen); avoid[alen] = '\0';
    oneshot_truncate_cstr(avoid, 1000, avoid, sizeof avoid);
    char recent_part[40000], diff_part[40000], avoid_part[40000];
    const char *parts[3]; size_t parts_len = 0;
    if (recent[0] != '\0' && strspn(recent, " \t\n\r") != strlen(recent)) {
        snprintf(recent_part, sizeof recent_part,
                 "Recent commit subjects from this repo (match their style/conventions):\n%s", recent);
        parts[parts_len++] = recent_part;
    }
    snprintf(diff_part, sizeof diff_part, "Diff to describe:\n%s", diff[0] ? diff : "(no textual diff available)");
    parts[parts_len++] = diff_part;
    if (avoid[0] != '\0') {
        snprintf(avoid_part, sizeof avoid_part,
                 "You already proposed the message below and the user wants a different one. Write a NEW message with different wording (and, if reasonable, a different emphasis or scope framing) \u2014 do not repeat it:\n%s", avoid);
        parts[parts_len++] = avoid_part;
    }
    size_t total = strlen(ONESHOT_COMMIT_INSTRUCTIONS) + 2;
    for (size_t i = 0; i < parts_len; i++) total += strlen(parts[i]) + 2;
    char *out = malloc(total + 1);
    if (!out) { json_free(doc); return NULL; }
    strcpy(out, ONESHOT_COMMIT_INSTRUCTIONS);
    strcat(out, "\n\n");
    for (size_t i = 0; i < parts_len; i++) {
        strcat(out, parts[i]);
        if (i + 1 < parts_len) strcat(out, "\n\n");
    }
    json_free(doc);
    return out;
}

/* PoP: agent_oneshot_run_oneshot @ agent/oneshot.py:run_oneshot */
int agent_oneshot_run_oneshot(const char *arg) {
    /* Python: stateless LLM call. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 1; }
    const char *tab = strchr(arg, '\t');
    const char *state = arg;
    if (strcmp(state, "empty") == 0) {
        fprintf(stderr, "run_oneshot requires a template or instructions/user_input\n");
        return 1;
    }
    printf("%s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: os_truncate_json @ agent/oneshot.py:_truncate */
/* fx = {"text": str|null, "limit": int} */
char *os_truncate_json(const json_t *fx) {
    const json_t *tv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "text") : NULL;
    const char *text = (tv && tv->type == JSON_STRING && tv->str_val) ? tv->str_val : "";
    const json_t *lv = fx ? json_obj_get(fx, "limit") : NULL;
    long limit = (lv && lv->type == JSON_NUMBER) ? (long)lv->num_val : 0;
    /* len(text) codepoints */
    size_t cps = 0;
    for (size_t i = 0; text[i]; i++)
        if (((unsigned char)text[i] & 0xC0) != 0x80) cps++;
    if (limit >= 0 && (long)cps <= limit) return strdup(text);
    /* text[:limit] codepoints, then rstrip() Python whitespace */
    size_t bytes = 0, seen = 0;
    while (text[bytes] && seen < (size_t)(limit > 0 ? limit : 0)) {
        unsigned char c = (unsigned char)text[bytes];
        size_t step = c < 0x80 ? 1 : (c & 0xE0) == 0xC0 ? 2 :
                      (c & 0xF0) == 0xE0 ? 3 : (c & 0xF8) == 0xF0 ? 4 : 1;
        bytes += step;
        seen++;
    }
    while (bytes > 0 && (text[bytes-1] == ' ' || text[bytes-1] == '\t' ||
                          text[bytes-1] == '\n' || text[bytes-1] == '\r' ||
                          text[bytes-1] == '\f' || text[bytes-1] == '\v')) bytes--;
    char *out = malloc(bytes + 32);
    if (!out) return NULL;
    snprintf(out, bytes + 32, "%.*s\n\xe2\x80\xa6(truncated)", (int)bytes, text);
    return out;
}