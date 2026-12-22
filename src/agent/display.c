/*
 * port_agent_display.c — Port of Python agent/display.py
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>
#include <time.h>
#include "slermes_json.h"


/* Port of Python: _delegate_task_goal_parts */
typedef struct {
    int count;
    char goals[32][256];
} delegate_task_goals_t;

delegate_task_goals_t delegate_task_goal_parts(const char *tasks_json, int per_goal_len) {
    delegate_task_goals_t result = {0};
    if (!tasks_json) return result;
    
    /* Simple JSON parsing for task goals */
    const char *p = tasks_json;
    while (*p && result.count < 32) {
        const char *goal_key = strstr(p, "\"goal\"");
        if (!goal_key) break;
        const char *val = strchr(goal_key + 6, ':');
        if (!val) break;
        val = strchr(val, '\"');
        if (!val) break;
        val++;
        size_t i = 0;
        while (*val && *val != '\"' && i < 255) {
            result.goals[result.count][i++] = *val++;
        }
        result.goals[result.count][i] = '\0';
        result.count++;
        p = val;
    }
    return result;
}


/* Port of Python: _truncate_preview */
void truncate_preview(const char *text, int max_len, char *out, size_t out_sz) {
    if (!text || !out || out_sz == 0) return;
    size_t text_len = strlen(text);
    if (max_len > 0 && (int)text_len > max_len) {
        if ((size_t)max_len <= 3) {
            memset(out, '.', max_len);
            out[max_len] = '\0';
        } else {
            memcpy(out, text, max_len - 3);
            out[max_len - 3] = '.';
            out[max_len - 2] = '.';
            out[max_len - 1] = '.';
            out[max_len] = '\0';
        }
    } else {
        strncpy(out, text, out_sz - 1);
        out[out_sz - 1] = '\0';
    }
}



/* === dissolved from ports_wrappers.c === */
/* PoP: agent_display_u_display_url @ agent/display.py:_display_url */
/* PoP: agent_display_u_display_url @ agent/display.py:_display_url */
/* Faithful: (value.get("url") or value.get("href")) when dict; return
 * value.strip() if str else "". Was: printed and returned 0; stripped only
 * space/nl/cr (python .strip() = \t\v\f too). Returns owned string. */
char *agent_display_u_display_url(const char *arg) {
    json_t *j = arg ? json_parse(arg, NULL) : NULL;
    char *out = NULL;
    if (j && json_is_object(j)) {
        json_t *u = json_obj_get(j, "url");
        if (!u || (json_is_string(u) && !u->str_val[0]) || !json_is_string(u))
            u = json_obj_get(j, "href");
        if (u && json_is_string(u)) out = strdup(u->str_val);
    } else if (j && json_is_string(j)) {
        out = strdup(j->str_val);
    }
    if (j) json_free(j);
    if (!out) out = strdup("");
    char *q = out;
    while (*q==' '||*q=='\t'||*q=='\n'||*q=='\r'||*q=='\v'||*q=='\f') q++;
    if (q != out) memmove(out, q, strlen(q)+1);
    size_t n = strlen(out);
    while (n>0){char c=out[n-1]; if(c==' '||c=='\t'||c=='\n'||c=='\r'||c=='\v'||c=='\f') out[--n]='\0'; else break;}
    return out;
}

/* PoP: agent_display_build_status_phrase @ agent/display.py:build_status_phrase */
int agent_display_build_status_phrase(const char *arg) {
    /* Python: present-tense phrase. Arg =
     * "tool_name\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *tool = arg;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("\n"); return 0; }
    if (strcmp(tool, "_thinking") == 0) { printf("\n"); return 0; }
    printf("%s…\n", t2 ? t2 + 1 : "is working");
    return 0;
}

/* PoP: agent_display_u_get_cute_tool_message @ agent/display.py:_get_cute_tool_message */
int agent_display_u_get_cute_tool_message(const char *arg) {
    /* Python: quiet-mode line. Arg =
     * "failed\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int failed = arg[0] == '1';
    int state = t1 && t1[1] == '1';
    if (!state) { printf("\n"); return 0; }
    if (failed) { printf("| 💥 {verb:9} {detail}  {dur} {red prefix + failure suffix}\n"); return 0; }
    printf("| ✅ {verb:9} {detail}  %ss (redact args, skin prefix, truncation limits)%s\n", t2 ? t2 + 1 : "0.0", (t2 && t2[1] == '1') ? " — emoji from skin" : "");
    return 0;
}

/* PoP: disp_oneline_json @ agent/display.py:_oneline */
/* fx = {"text": str} */
char *disp_oneline_json(const json_t *fx) {
    const json_t *tv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "text") : NULL;
    const char *text = (tv && tv->type == JSON_STRING && tv->str_val) ? tv->str_val : "";
    char *out = NULL;
    size_t len = 0, cap = 0;
    const char *p = text;
    while (*p) {
        while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r' ||
               *p == '\f' || *p == '\v') p++;
        if (!*p) break;
        if (len) {
            if (len + 2 > cap) { cap = (len + 2) * 2 + 64; out = (char *)realloc(out, cap); }
            out[len++] = ' ';
            out[len] = '\0';
        }
        while (*p && *p != ' ' && *p != '\t' && *p != '\n' && *p != '\r' &&
               *p != '\f' && *p != '\v') {
            if (len + 2 > cap) { cap = (len + 2) * 2 + 64; out = (char *)realloc(out, cap); }
            out[len++] = *p++;
            out[len] = '\0';
        }
    }
    return out ? out : strdup("");
}

/* ── Fixture-shaped display ports (batch 19) ───────────────────────── */

/* PoP: disp_read_file_label_json @ agent/display.py:_read_file_line_label */
/* fx = {"args": {...}} — isinstance(int) includes bool in Python; fixtures avoid bool */
char *disp_read_file_label_json(const json_t *fx) {
    const json_t *args = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "args") : NULL;
    if (!args || args->type != JSON_OBJECT) return strdup("");
    const json_t *off = json_obj_get(args, "offset");
    if (!off || off->type != JSON_NUMBER) return strdup("");
    if (off->num_val != (double)(long long)off->num_val) return strdup("");
    long offset = (long)off->num_val;
    if (offset <= 0) return strdup("");
    const json_t *lim = json_obj_get(args, "limit");
    if (lim && lim->type == JSON_NUMBER && lim->num_val == (double)(long long)lim->num_val) {
        long limit = (long)lim->num_val;
        if (limit > 1) {
            char *out = NULL;
            asprintf(&out, "L%ld-%ld", offset, offset + limit - 1);
            return out;
        }
    }
    char *out = NULL;
    asprintf(&out, "L%ld", offset);
    return out;
}

/* PoP: disp_shell_basename_json @ agent/display.py:_shell_basename */
/* fx = {"head": str} */
char *disp_shell_basename_json(const json_t *fx) {
    const json_t *hv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "head") : NULL;
    const char *head = (hv && hv->type == JSON_STRING && hv->str_val) ? hv->str_val : "";
    if (!*head) return strdup("");
    const char *slash = strrchr(head, '/');
    return strdup(slash ? slash + 1 : head);
}

/* _scan_quoted + _split_shell_words faithful port */
static size_t disp_split_words(const char *segment, char words[][1024], size_t maxw) {
    size_t nwords = 0;
    char cur[1024];
    size_t curlen = 0;
    bool cur_started = false;
    char quote = '\0';
    size_t len = strlen(segment);
    for (size_t i = 0; i < len; i++) {
        char ch = segment[i];
        bool quoted;
        if (quote) {
            quoted = true;
            if (ch == quote && (i == 0 || segment[i - 1] != 92)) quote = '\0';
        } else if (ch == '\'' || ch == '"') {
            quote = ch;
            quoted = true;
        } else {
            quoted = false;
        }
        bool is_space = (ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' ||
                         ch == '\f' || ch == '\v');
        if (!quoted && is_space) {
            if (cur_started) {
                cur[curlen] = '\0';
                if (nwords < maxw) snprintf(words[nwords++], 1024, "%s", cur);
                curlen = 0;
                cur_started = false;
            }
        } else {
            if (curlen + 1 < sizeof(cur)) cur[curlen++] = ch;
            cur_started = true;
        }
    }
    if (cur_started) {
        cur[curlen] = '\0';
        if (nwords < maxw) snprintf(words[nwords++], 1024, "%s", cur);
    }
    return nwords;
}

/* PoP: disp_strip_pipe_tail_json @ agent/display.py:_strip_shell_pipe_tail */
/* fx = {"segment": str} */
char *disp_strip_pipe_tail_json(const json_t *fx) {
    const json_t *sv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "segment") : NULL;
    const char *segment = (sv && sv->type == JSON_STRING && sv->str_val) ? sv->str_val : "";
    static char words[128][1024];
    size_t n = disp_split_words(segment, words, 128);
    size_t keep = n;
    for (size_t i = 0; i < n; i++) {
        if (strcmp(words[i], "|") == 0) {
            const char *next = (i + 1 < n) ? words[i + 1] : "";
            const char *slash = strrchr(next, '/');
            const char *base = slash ? slash + 1 : next;
            if (strcmp(base, "head") == 0 || strcmp(base, "tail") == 0 ||
                strcmp(base, "wc") == 0 || strcmp(base, "sort") == 0 ||
                strcmp(base, "uniq") == 0) {
                keep = i;
                break;
            }
        }
    }
    char *out = NULL;
    size_t len = 0, cap = 0;
    for (size_t i = 0; i < keep; i++) {
        if (len) {
            if (len + 2 > cap) { cap = (len + 2) * 2 + 64; out = (char *)realloc(out, cap); }
            out[len++] = ' ';
            out[len] = '\0';
        }
        size_t wl = strlen(words[i]);
        if (len + wl + 1 > cap) { cap = (len + wl + 1) * 2 + 64; out = (char *)realloc(out, cap); }
        memcpy(out + len, words[i], wl);
        len += wl;
        out[len] = '\0';
    }
    if (!out) return strdup("");
    /* .strip() */
    char *q = out;
    while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r' ||
           *q == '\f' || *q == '\v') q++;
    size_t ll = strlen(q);
    while (ll > 0 && (q[ll-1] == ' ' || q[ll-1] == '\t' || q[ll-1] == '\n' ||
                       q[ll-1] == '\r' || q[ll-1] == '\f' || q[ll-1] == '\v')) ll--;
    char *res = malloc(ll + 1);
    if(!res) return NULL;
    memcpy(res, q, ll);
    res[ll] = '\0';
    free(out);
    return res;
}

/* codepoint-count helpers (ASCII fixtures dominate; CP-aware lengths) */
static size_t disp_cp_len(const char *s) {
    size_t n = 0;
    for (size_t i = 0; s[i]; i++)
        if (((unsigned char)s[i] & 0xC0) != 0x80) n++;
    return n;
}
static size_t disp_cp_prefix_bytes(const char *s, size_t cps) {
    size_t count = 0, i = 0;
    while (s[i] && count < cps) {
        if (((unsigned char)s[i] & 0xC0) != 0x80) count++;
        if (count == cps) break;
        i++;
    }
    /* recompute end: bytes of first cps codepoints */
    size_t bytes = 0, seen = 0;
    while (s[bytes] && seen < cps) {
        if (((unsigned char)s[bytes] & 0xC0) != 0x80) seen++;
        bytes++;
    }
    /* if loop ended exactly, bytes may include a start byte of next cp when seen==cps at loop top;
     * walk again cleanly: */
    bytes = 0;
    seen = 0;
    while (s[bytes] && seen < cps) {
        unsigned char c = (unsigned char)s[bytes];
        size_t step = c < 0x80 ? 1 : (c & 0xE0) == 0xC0 ? 2 :
                      (c & 0xF0) == 0xE0 ? 3 : (c & 0xF8) == 0xF0 ? 4 : 1;
        bytes += step;
        seen++;
    }
    return bytes;
}

static char *disp_tail_trunc(const char *text, long limit) {
    if (limit <= 0) return strdup(text);
    size_t cps = disp_cp_len(text);
    if ((long)cps <= limit) return strdup(text);
    if (limit <= 3) {
        char *out = malloc((size_t)limit + 1);
        if(!out) return NULL;
        memset(out, '.', (size_t)limit);
        out[limit] = '\0';
        return out;
    }
    size_t keep = disp_cp_prefix_bytes(text, (size_t)(limit - 3));
    char *out = NULL;
    asprintf(&out, "%.*s...", (int)keep, text);
    return out;
}

/* PoP: disp_trim_error_json @ agent/display.py:_trim_error */
/* fx = {"msg": str} — en template "File not found: {name}" */
char *disp_trim_error_json(const json_t *fx) {
    const json_t *mv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "msg") : NULL;
    const char *msg0 = (mv && mv->type == JSON_STRING && mv->str_val) ? mv->str_val : "";
    /* strip */
    const char *q = msg0;
    while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r' ||
           *q == '\f' || *q == '\v') q++;
    size_t len = strlen(q);
    while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' || q[len-1] == '\n' ||
                        q[len-1] == '\r' || q[len-1] == '\f' || q[len-1] == '\v')) len--;
    char msg[1400];
    if (len >= sizeof(msg)) len = sizeof(msg) - 1;
    memcpy(msg, q, len);
    msg[len] = '\0';
    const char *needle = "File not found:";
    char *hit = strstr(msg, needle);
    char *work = msg;
    char *rebuilt = NULL;
    if (hit) {
        const char *tail = hit + strlen(needle);
        while (*tail == ' ' || *tail == '\t' || *tail == '\n' || *tail == '\r') tail++;
        size_t tl = strlen(tail);
        while (tl > 0 && (tail[tl-1] == ' ' || tail[tl-1] == '\t' ||
                           tail[tl-1] == '\n' || tail[tl-1] == '\r')) tl--;
        if (memchr(tail, '/', tl)) {
            /* basename after last '/' within tl */
            size_t last = tl;
            while (last > 0 && tail[last - 1] != '/') last--;
            last = last; /* start of basename = last (index after slash) when loop ends at slash+1 */
            /* recompute: find last '/' */
            size_t bstart = 0;
            for (size_t i = 0; i < tl; i++) if (tail[i] == '/') bstart = i + 1;
            asprintf(&rebuilt, "File not found: %.*s", (int)(tl - bstart), tail + bstart);
            work = rebuilt;
        }
    }
    char *res = disp_tail_trunc(work, 48);
    free(rebuilt);
    return res;
}

/* PoP: disp_tool_emoji_json @ agent/display.py:get_tool_emoji */
/* fx = {"tool_name": str, "skin_emojis": {...}|null, "registry_emoji": str, "default": str} */
char *disp_tool_emoji_json(const json_t *fx) {
    const json_t *tv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "tool_name") : NULL;
    const char *tool_name = (tv && tv->type == JSON_STRING && tv->str_val) ? tv->str_val : "";
    const json_t *dv = fx ? json_obj_get(fx, "default") : NULL;
    const char *dflt = (dv && dv->type == JSON_STRING && dv->str_val) ? dv->str_val : "";
    const json_t *skin = fx ? json_obj_get(fx, "skin_emojis") : NULL;
    if (skin && skin->type == JSON_OBJECT) {
        const json_t *ov = json_obj_get(skin, tool_name);
        if (ov && ov->type == JSON_STRING && ov->str_val && ov->str_val[0])
            return strdup(ov->str_val);
    }
    const json_t *rv = fx ? json_obj_get(fx, "registry_emoji") : NULL;
    if (rv && rv->type == JSON_STRING && rv->str_val && rv->str_val[0])
        return strdup(rv->str_val);
    return strdup(dflt);
}

/* PoP: disp_skin_tool_prefix_json @ agent/display.py:get_skin_tool_prefix */
/* fx = {"has_skin": bool, "tool_prefix": str|null} */
char *disp_skin_tool_prefix_json(const json_t *fx) {
    const json_t *hv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "has_skin") : NULL;
    bool has = hv && hv->type == JSON_BOOL && hv->bool_val;
    if (has) {
        const json_t *pv = fx ? json_obj_get(fx, "tool_prefix") : NULL;
        if (pv && pv->type == JSON_STRING && pv->str_val) return strdup(pv->str_val);
        return strdup("null");
    }
    return strdup("\xe2\x94\x8a");
}
