/*
 * yaml.c — Standalone YAML config parser for C.
 * Parses key:value, nested indent, lists, comments. Zero external deps.
 * Never calls exit(). Returns NULL on OOM.
 * MIT License — WuBu Slermes Project
 */

#include "slermes_json.h"   /* yaml_dump_json emits from a json_t document */
#include "yaml.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>

/* ================================================================
 *  Internal helpers — graceful OOM
 * ================================================================ */

static bool oom_flag = false;

static void *xmalloc(size_t sz) {
    if (oom_flag) return NULL;
    void *p = malloc(sz ? sz : 1);
    if (!p) { oom_flag = true; return NULL; }
    return p;
}

static void *xrealloc(void *p, size_t sz) {
    if (oom_flag) return NULL;
    void *r = realloc(p, sz ? sz : 1);
    if (!r) { oom_flag = true; return NULL; }
    return r;
}

static char *xstrdup(const char *s) {
    if (!s) return NULL;
    size_t n = strlen(s);
    char *d = (char *)xmalloc(n + 1);
    if (!d) return NULL;
    memcpy(d, s, n + 1);
    return d;
}

/* ================================================================
 *  Internal tree
 * ================================================================ */

typedef enum { YVAL_STRING, YVAL_LIST, YVAL_MAP } yaml_val_type_t;

typedef struct yaml_entry {
    char *key;
    yaml_val_type_t type;
    char *str_val;
    /* Set when the scalar was written WITH quotes. PyYAML types a scalar by its syntax, not
     * only its content: '96000' and 'true' are STRINGS, 96000 and true are not. Without this
     * flag the reader coerced quoted scalars and every quoted number/boolean changed type. */
    bool quoted;
    struct yaml_entry **items;
    size_t item_count;
    struct yaml_entry **children;
    size_t child_count;
} yaml_entry_t;

struct yaml_doc {
    yaml_entry_t *root;
};

/* ================================================================
 *  Lexer
 * ================================================================ */

typedef struct {
    const char *text;
    size_t len;
    size_t pos;
} yaml_lexer_t;

typedef struct {
    char   *line;
    char   *raw;
    int     indent;
    size_t  lineno;
} yaml_line_t;

static void lex_init(yaml_lexer_t *lx, const char *text) {
    lx->text = text;
    lx->len = strlen(text);
    lx->pos = 0;
}

static bool lex_next(yaml_lexer_t *lx, yaml_line_t *line) {
    memset(line, 0, sizeof(*line));
    if (lx->pos >= lx->len) return false;

    const char *start = lx->text + lx->pos;
    const char *end = start;
    /* CRLF: '\r' ends a line just like '\n', and the pair is consumed together.
     * Without this a value kept the CR ("claude-3\r"), so every config.yaml the
     * user touched in a Windows editor read back with a trailing carriage return
     * -- model ids, provider names and profile descriptions all came out one
     * byte longer than they were written, and every equality check failed. */
    while (lx->pos < lx->len && lx->text[lx->pos] != '\n' && lx->text[lx->pos] != '\r') {
        lx->pos++;
        end = lx->text + lx->pos;
    }
    if (lx->pos < lx->len) {
        if (lx->text[lx->pos] == '\r' && lx->pos + 1 < lx->len && lx->text[lx->pos + 1] == '\n')
            lx->pos += 2;
        else
            lx->pos++;
    }

    size_t raw_len = (size_t)(end - start);
    line->raw = (char *)xmalloc(raw_len + 1);
    if (!line->raw) return false;
    memcpy(line->raw, start, raw_len);
    line->raw[raw_len] = '\0';

    line->indent = 0;
    while (line->raw[line->indent] == ' ') line->indent++;

    const char *p = line->raw + line->indent;
    const char *comment = NULL;
    /* Scan for a comment '#', but NOT inside quoted strings — YAML values
     * like `background: "#0b0e1a"` must keep their hex colors. Per YAML,
     * '#' starts a comment at line start or after whitespace. */
    {
        char quote = '\0';
        for (const char *q = p; *q; q++) {
            if (quote) {
                if (*q == quote) quote = '\0';
                continue;
            }
            if (*q == '"' || *q == '\'') { quote = *q; continue; }
            if (*q == '#' && (q == p || *(q-1) == ' ' || *(q-1) == '\t')) {
                comment = q;
                break;
            }
        }
    }
    size_t content_end = comment ? (size_t)(comment - line->raw) : raw_len;
    while (content_end > 0 && (line->raw[content_end-1] == ' ' || line->raw[content_end-1] == '\t'
                               || line->raw[content_end-1] == '\r'))
        content_end--;

    size_t clen = content_end - (size_t)line->indent;
    line->line = (char *)xmalloc(clen + 1);
    if (!line->line) return false;
    memcpy(line->line, p, clen);
    line->line[clen] = '\0';
    return true;
}

static void line_free(yaml_line_t *line) {
    free(line->raw);
    free(line->line);
}

/* ================================================================
 *  Parser — same logic as original slermes_yaml
 * ================================================================ */

static yaml_entry_t *new_entry(const char *key) {
    yaml_entry_t *e = (yaml_entry_t *)xmalloc(sizeof(yaml_entry_t));
    if (!e) return NULL;
    memset(e, 0, sizeof(*e));
    e->key = key ? xstrdup(key) : NULL;
    return e;
}

static void free_entry(yaml_entry_t *e) {
    if (!e) return;
    free(e->key);
    free(e->str_val);
    for (size_t i = 0; i < e->item_count; i++) free_entry(e->items[i]);
    free(e->items);
    for (size_t i = 0; i < e->child_count; i++) free_entry(e->children[i]);
    free(e->children);
    free(e);
}

/* PyYAML's separator rule: the key/value ':' is the first one OUTSIDE quotes that is
 * followed by a space or end of line. strchr() took the first ':' unconditionally, so
 * a quoted key containing ':' (the model@url keys yaml.safe_dump writes) was split in
 * the middle of the quote. */
static char *yaml_find_sep(char *line);

static yaml_entry_t *parse_map(yaml_line_t *lines, size_t count,
                                int parent_indent, size_t *consumed, char **err);

static yaml_entry_t *parse_value(const char *val_str) {
    yaml_entry_t *e = new_entry(NULL);
    if (!e) return NULL;
    e->type = YVAL_STRING;
    e->str_val = xstrdup(val_str ? val_str : "");
    return e;
}

/* Split a flow collection body on TOP-LEVEL commas, respecting quotes and nesting.
 * Returns the number of parts and fills cuts[] with [start,end) offsets into body. */
static int flow_split(const char *body, size_t len, size_t *cuts, int max_parts) {
    int depth = 0, parts = 0;
    char q = 0;
    size_t start = 0;
    for (size_t i = 0; i < len; i++) {
        char c = body[i];
        if (q) { if (c == q) q = 0; continue; }
        if (c == '\'' || c == '"') { q = c; continue; }
        if (c == '[' || c == '{') depth++;
        else if (c == ']' || c == '}') depth--;
        else if (c == ',' && depth == 0) {
            if (parts + 1 >= max_parts) break;
            cuts[parts * 2] = start;
            cuts[parts * 2 + 1] = i - start;
            parts++;
            start = i + 1;
        }
    }
    if (parts + 1 < max_parts) {
        cuts[parts * 2] = start;
        cuts[parts * 2 + 1] = len - start;
        parts++;
    }
    return parts;
}

/* Trim leading/trailing spaces of a slice into a malloc'd string. */
static char *flow_slice(const char *s, size_t len) {
    while (len && (*s == ' ' || *s == '\t')) { s++; len--; }
    while (len && (s[len - 1] == ' ' || s[len - 1] == '\t')) len--;
    char *out = (char *)xmalloc(len + 1);
    if (!out) return NULL;
    memcpy(out, s, len);
    out[len] = '\0';
    return out;
}

static void parse_inline(yaml_entry_t *e, const char *val);

/* [a, b, {c: 1}] and {a: 1, b: [2]} -- flow collections. PyYAML/ruamel resolve items by the same
 * rules as block scalars, so items go through parse_inline recursively. */
static void parse_flow(yaml_entry_t *e, const char *val, size_t vlen) {
    char open = val[0];
    const char *body = val + 1;
    size_t blen = vlen - 2;            /* drop the closing bracket */
    int is_map = (open == '{');

    size_t *cuts = (size_t *)xmalloc(sizeof(size_t) * 2 * 256);
    if (!cuts) return;
    int parts = flow_split(body, blen, cuts, 256);

    if (!is_map) {
        e->type = YVAL_LIST;
        e->items = (yaml_entry_t **)xmalloc(sizeof(yaml_entry_t *) * (size_t)(parts ? parts : 1));
        e->item_count = 0;
        for (int i = 0; parts > 0 && i < parts; i++) {
            char *part = flow_slice(body + cuts[i * 2], cuts[i * 2 + 1]);
            if (!part) continue;
            if (!*part) { free(part); continue; }      /* trailing comma: no empty item */
            yaml_entry_t *item = new_entry(NULL);
            if (item) { parse_inline(item, part); e->items[e->item_count++] = item; }
            free(part);
        }
        free(cuts);
        return;
    }

    e->type = YVAL_MAP;
    e->children = (yaml_entry_t **)xmalloc(sizeof(yaml_entry_t *) * (size_t)(parts ? parts : 1));
    e->child_count = 0;
    for (int i = 0; parts > 0 && i < parts; i++) {
        char *part = flow_slice(body + cuts[i * 2], cuts[i * 2 + 1]);
        if (!part) continue;
        if (!*part) { free(part); continue; }
        char *sep = yaml_find_sep(part);              /* ':' followed by space or EOL, outside quotes */
        if (!sep) { sep = strchr(part, ':'); }        /* {a:1} is legal in flow context */
        if (!sep) { free(part); continue; }
        *sep = '\0';
        char *key = flow_slice(part, strlen(part));
        char *v = flow_slice(sep + 1, strlen(sep + 1));
        if (key && v) {
            /* strip matching quotes from the key, as block keys do */
            size_t kl = strlen(key);
            if (kl >= 2 && ((key[0] == '\'' && key[kl-1] == '\'') || (key[0] == '"' && key[kl-1] == '"'))) {
                memmove(key, key + 1, kl - 2);
                key[kl - 2] = '\0';
            }
            yaml_entry_t *child = new_entry(key);
            if (child) { parse_inline(child, v); e->children[e->child_count++] = child; }
        }
        free(key); free(v); free(part);
    }
    free(cuts);
}

static void parse_inline(yaml_entry_t *e, const char *val) {
    while (*val == ' ') val++;
    if (*val == '\0') {
        e->type = YVAL_STRING;
        e->str_val = xstrdup("");
        return;
    }
    {
        size_t vn = strlen(val);
        if (vn >= 2 && ((val[0] == '[' && val[vn - 1] == ']') ||
                        (val[0] == '{' && val[vn - 1] == '}'))) {
            parse_flow(e, val, vn);
            return;
        }
    }
    if (val[0] == '-' && (val[1] == ' ' || val[1] == '\0')) {
        e->type = YVAL_LIST;
        val += 1;
        while (*val == ' ') val++;
        yaml_entry_t *item = parse_value(val);
        e->items = (yaml_entry_t **)xmalloc(sizeof(yaml_entry_t *));
        if (e->items) { e->items[0] = item; e->item_count = 1; }
        return;
    }
    e->type = YVAL_STRING;
    /* Strip matching surrounding quotes (YAML flow scalars).
     * Double-quoted: process \n \t \" \\ escapes. Single-quoted: literal,
     * with '' -> '. Unquoted: stored verbatim (line already right-trimmed). */
    size_t vlen = strlen(val);
    if (vlen >= 2 && val[0] == '"' && val[vlen-1] == '"') {
        e->quoted = true;
        char *buf = (char *)xmalloc(vlen);  /* <= vlen-1 chars + NUL */
        if (!buf) { e->str_val = xstrdup(val); return; }
        size_t bi = 0;
        for (size_t k = 1; k < vlen - 1; k++) {
            if (val[k] == '\\' && k + 1 < vlen - 1) {
                char c = val[++k];
                switch (c) {
                    case 'n':  buf[bi++] = '\n'; break;
                    case 't':  buf[bi++] = '\t'; break;
                    case 'r':  buf[bi++] = '\r'; break;
                    case '"':  buf[bi++] = '"';  break;
                    case '\\': buf[bi++] = '\\'; break;
                    case '0':  buf[bi++] = '\0'; break;
                    default:   buf[bi++] = c;    break;
                }
            } else {
                buf[bi++] = val[k];
            }
        }
        buf[bi] = '\0';
        e->str_val = buf;
        return;
    }
    if (vlen >= 2 && val[0] == '\'' && val[vlen-1] == '\'') {
        e->quoted = true;
        char *buf = (char *)xmalloc(vlen);
        if (!buf) { e->str_val = xstrdup(val); return; }
        size_t bi = 0;
        for (size_t k = 1; k < vlen - 1; k++) {
            if (val[k] == '\'' && k + 1 < vlen - 1 && val[k+1] == '\'') {
                buf[bi++] = '\'';
                k++;
            } else {
                buf[bi++] = val[k];
            }
        }
        buf[bi] = '\0';
        e->str_val = buf;
        return;
    }
    e->str_val = xstrdup(val);
}

/* See the declaration above. */
static char *yaml_find_sep(char *line)
{
    char q = 0;
    for (char *p = line; *p; p++) {
        if (q) { if (*p == q) q = 0; continue; }
        if (*p == '\'' || *p == '"') { q = *p; continue; }
        if (*p == ':' && (p[1] == ' ' || p[1] == 0)) return p;
    }
    return NULL;
}

static yaml_entry_t *parse_map(yaml_line_t *lines, size_t count,
                                int parent_indent, size_t *consumed, char **err)
{
    yaml_entry_t *map = new_entry(NULL);
    if (!map) return NULL;
    map->type = YVAL_MAP;
    *consumed = 0;

    size_t i = 0;
    bool saw_key = false;   /* saw a key: entry at this level */
    bool saw_seq = false;   /* saw a "- " item at this level (pure list) */
    while (i < count) {
        yaml_line_t *ln = &lines[i];
        if (ln->indent <= parent_indent) break;
        if (ln->line[0] == '\0') { i++; continue; }

        /* Document markers: PyYAML's yaml.parse accepts multi-document
         * streams ("---" / "..." separators). Skip them. */
        if (strcmp(ln->line, "---") == 0 || strcmp(ln->line, "...") == 0) {
            i++;
            continue;
        }

        char *colon = yaml_find_sep(ln->line);
        if (!colon) {
            if (ln->line[0] == '-' && (ln->line[1] == ' ' || ln->line[1] == '\0')) {
                /* A "- " sequence item at this level. PyYAML forbids mixing
                 * block-sequence items and block-mapping keys at the same
                 * indentation ("while parsing a block collection"). */
                if (saw_key) {
                    if (err) *err = xstrdup("ParserError: while parsing a block collection");
                    free_entry(map);
                    return NULL;
                }
                saw_seq = true;
                i++;
                continue;
            }
            if (err) *err = xstrdup("expected ':' in YAML line");
            free_entry(map);
            return NULL;
        }
        /* PyYAML forbids mixing block-sequence items and block-mapping keys
         * at the same indentation, in either order. */
        if (saw_seq) {
            if (err) *err = xstrdup("ParserError: while parsing a block collection");
            free_entry(map);
            return NULL;
        }
        saw_key = true;

        /* PyYAML rejects an empty mapping key (`: value`) with a
         * ParserError while parsing a block mapping. */
        {
            size_t klen = (size_t)(colon - ln->line);
            size_t k = 0;
            while (k < klen && ln->line[k] == ' ') k++;
            if (k == klen) {
                if (err) *err = xstrdup("ParserError: while parsing a block mapping");
                free_entry(map);
                return NULL;
            }
        }

        size_t key_len = (size_t)(colon - ln->line);
        char *key = (char *)xmalloc(key_len + 1);
        if (!key) { free_entry(map); return NULL; }
        memcpy(key, ln->line, key_len);
        key[key_len] = '\0';
        while (key_len > 0 && key[key_len-1] == ' ') key[--key_len] = '\0';

        /* PyYAML strips matching quotes from a key: 'm@http://h:1' -> m@http://h:1. */
        if (key_len >= 2 && ((key[0] == '\'' && key[key_len-1] == '\'') ||
                             (key[0] == '"' && key[key_len-1] == '"'))) {
            memmove(key, key + 1, key_len - 2);
            key_len -= 2;
            key[key_len] = 0;
        }
        yaml_entry_t *child = new_entry(key);
        free(key);
        if (!child) { free_entry(map); return NULL; }

        const char *val = colon + 1;
        /* PyYAML: only a BARE key (`a:` with nothing after the colon) may
         * open a nested block; any inline value token (even `""`) makes a
         * deeper-indented key line an error ("while parsing a block mapping"
         * / "mapping values are not allowed here"). */
        const char *val_scan = val;
        while (*val_scan == ' ') val_scan++;
        bool has_inline_value = (*val_scan != '\0');

        /* PyYAML rejects a plain (unquoted) scalar containing ": " —
         * "mapping values are not allowed here". Quoted/flow values keep
         * colons fine (e.g. `a: "b: c"`, `a: http://x`). A colon is only
         * illegal when followed by whitespace or EOL outside quotes/flow. */
        if (has_inline_value && *val_scan != '"' && *val_scan != '\'' &&
            *val_scan != '[' && *val_scan != '{') {
            bool flow = false;
            for (const char *q = val_scan; *q; q++) {
                if (*q == '"' || *q == '\'') { /* skip quoted span */
                    char quote = *q;
                    q++;
                    while (*q && *q != quote) q++;
                    if (!*q) break;
                    continue;
                }
                if (*q == '[' || *q == '{') flow = true;
                else if (*q == ']' || *q == '}') flow = false;
                else if (*q == ':' && (q[1] == ' ' || q[1] == '\0') && !flow) {
                    if (err) *err = xstrdup("ScannerError: mapping values are not allowed here");
                    free_entry(map);
                    return NULL;
                }
            }
        }
        parse_inline(child, val);

        /* An opening flow bracket that never closes is a ScannerError, not a string: "name: [bad"
         * became the literal "[bad". Continuation lines are legal (a: [1,\n  2]), so only report
         * the error when no deeper-indented line follows to carry the closing bracket. */
        {
            const char *vs = val;
            while (*vs == ' ') vs++;
            if (*vs == '[' || *vs == '{') {
                int depth = 0;
                for (const char *q = vs; *q; q++) {
                    if (*q == '"' || *q == '\'') {
                        char quote = *q;
                        for (q++; *q && *q != quote; q++) if (*q == '\\') q++;
                        if (!*q) break;
                        continue;
                    }
                    if (*q == '[' || *q == '{') depth++;
                    else if (*q == ']' || *q == '}') depth--;
                }
                if (depth > 0 && (i + 1 >= count || lines[i + 1].indent <= ln->indent)) {
                    if (err) *err = xstrdup("ScannerError: expected ']', but got '<stream end>'");
                    free_entry(map);
                    return NULL;
                }
            }
        }

        if (child->type == YVAL_STRING) {
            size_t j = i + 1;
            if (j < count && lines[j].indent > ln->indent && lines[j].line[0] == '-') {
                child->type = YVAL_LIST;
                free(child->str_val);
                child->str_val = NULL;
                child->items = NULL;
                child->item_count = 0;

                const char *orig_val = colon + 1;
                while (*orig_val == ' ') orig_val++;
                if (*orig_val) {
                    child->items = (yaml_entry_t **)xmalloc(sizeof(yaml_entry_t *));
                    if (child->items) {
                        child->items[0] = parse_value(orig_val);
                        child->item_count = 1;
                    }
                }

                while (j < count && lines[j].indent > ln->indent) {
                    if (lines[j].line[0] == '-' && (lines[j].line[1] == ' ' || lines[j].line[1] == '\0')) {
                        int dash_indent = lines[j].indent;
                        const char *item_text = lines[j].line + 1;
                        while (*item_text == ' ') item_text++;
                        /* Column where item_text begins within the physical line
                         * (used as the synthetic indent for a mapping item). */
                        int item_col = dash_indent + (int)(item_text - (lines[j].line + 1)) + 1;

                        /* Does the item start a mapping ("key: value")? A colon
                         * followed by space or EOL marks a YAML key (so "http://x"
                         * is NOT treated as a key). */
                        bool item_is_map = false;
                        for (const char *q = item_text; *q; q++) {
                            if (*q == ':' && (q[1] == ' ' || q[1] == '\0')) { item_is_map = true; break; }
                        }
                        /* Continuation lines: deeper-indented than the dash line
                         * and before the next dash at this indent. */
                        size_t cont_start = j + 1, cont_end = cont_start;
                        while (cont_end < count && lines[cont_end].indent > dash_indent)
                            cont_end++;
                        if (cont_end > cont_start) item_is_map = true;

                        yaml_entry_t *item = NULL;
                        if (item_is_map && *item_text) {
                            /* Build a temp line array: synthetic first line for the
                             * inline "key: value" at item_col, then the real
                             * continuation lines. parse_map borrows .line pointers
                             * and never frees them, so shallow copies are safe. */
                            size_t nlines = 1 + (cont_end - cont_start);
                            yaml_line_t *tmp = (yaml_line_t *)xmalloc(nlines * sizeof(yaml_line_t));
                            if (tmp) {
                                tmp[0] = lines[j];
                                tmp[0].line = (char *)item_text;  /* borrowed */
                                tmp[0].indent = item_col;
                                for (size_t t = cont_start; t < cont_end; t++)
                                    tmp[1 + (t - cont_start)] = lines[t];
                                size_t used = 0;
                                item = parse_map(tmp, nlines, item_col - 1, &used, err);
                                free(tmp);
                            }
                        }
                        if (!item) {
                            /* A quoted SCALAR item keeps its quotes through parse_value ("'  '"
                             * instead of "  "), while mapping values are unquoted by
                             * parse_inline. Route quoted list items through the same unquoting so a
                             * list entry behaves like a mapping value. Measured: distribution_owned
                             * ["/a/", "b", "'  '"] vs the reference ["a", "b"]. */
                            const char *it = item_text;
                            if (*it == '\'' || *it == '"') {
                                char qch = *it;
                                const char *close = strchr(it + 1, qch);
                                if (close && close[1] == '\0') {
                                    size_t n = (size_t)(close - (it + 1));
                                    char *ub = (char *)xmalloc(n + 1);
                                    if (ub) { memcpy(ub, it + 1, n); ub[n] = '\0';
                                        item = parse_value(ub); free(ub); }
                                }
                            }
                            if (!item) item = parse_value(item_text);
                        }

                        child->items = (yaml_entry_t **)xrealloc(child->items,
                            (child->item_count + 1) * sizeof(yaml_entry_t *));
                        if (child->items)
                            child->items[child->item_count++] = item;
                        else if (item)
                            free_entry(item);
                        /* Skip past the continuation lines we just consumed. */
                        j = cont_end;
                        continue;
                    }
                    j++;
                }
                i = j - 1;
            } else {
                size_t k = i + 1;
                while (k < count && lines[k].line[0] == '\0') k++;
                if (k < count && lines[k].indent > ln->indent) {
                    /* PyYAML rejects an inline value followed by a
                     * deeper-indented key (`a: 1\n  b: 2`): "mapping values
                     * are not allowed here" / "while parsing a block mapping".
                     * Only a BARE key (no inline value) may open a nested
                     * block. Exceptions: unbalanced flow containers
                     * (`a: [1,\n  2]`) and block scalar indicators
                     * (`a: |\n  text`, `a: >\n  folded`) legitimately
                     * continue on deeper lines. */
                    bool flow_open = false;
                    bool block_ind = false;
                    const char *vs = val;
                    while (*vs == ' ') vs++;
                    if (*vs == '[' || *vs == '{') {
                        int depth = 0;
                        for (const char *q = vs; *q; q++) {
                            if (*q == '[' || *q == '{') depth++;
                            else if (*q == ']' || *q == '}') depth--;
                        }
                        flow_open = (depth > 0);
                    } else if (*vs == '|' || *vs == '>') {
                        /* block scalar indicator: |, |-, |+, >, >-, >+, |2, ... */
                        const char *q = vs + 1;
                        while (*q == '-' || *q == '+' || (*q >= '1' && *q <= '9')) q++;
                        while (*q == ' ') q++;
                        block_ind = (*q == '\0');
                    }
                    if (has_inline_value && !flow_open && !block_ind) {
                        if (err) *err = xstrdup("ScannerError: mapping values are not allowed here");
                        free_entry(map);
                        return NULL;
                    }
                    if (flow_open || block_ind) {
                        /* Consume the deeper-indented continuation lines as
                         * part of this value: flow content (`a: [1,\n  2]`)
                         * or literal/folded block scalar lines
                         * (`a: |\n  text`). PyYAML accepts both. */
                        size_t k0 = k;
                        while (k < count && lines[k].indent > ln->indent) k++;
                        if (flow_open && k == k0) {
                            /* "[bad" -- an opening bracket with no continuation and no closing
                             * bracket. PyYAML raises ScannerError; accepting it made the value the
                             * literal string "[bad", which the reference never returns. */
                            if (err) *err = xstrdup("ScannerError: expected ']', but got '<stream end>'");
                            free_entry(map);
                            return NULL;
                        }
                        i = k - 1;
                    } else {
                    free(child->str_val);
                    child->str_val = NULL;
                    child->type = YVAL_MAP;
                    size_t child_consumed = 0;
                    yaml_entry_t *submap = parse_map(&lines[k], count - k,
                                                       ln->indent, &child_consumed, err);
                    if (submap) {
                        child->children = submap->children;
                        child->child_count = submap->child_count;
                        free(submap->key);
                        free(submap);
                        i = k + child_consumed - 1;
                    }
                    }
                }
            }
        } else if (child->type == YVAL_MAP && child->child_count == 0) {
            /* Only a child that produced NO inline value needs its sub-mapping read from the
             * following lines. A FLOW mapping (`map: {a: 1}`) arrives here already typed AND
             * filled, and re-parsing the (empty) remainder overwrote child->children with an
             * empty submap -- the value rendered as {} while the parse itself was correct. */
            size_t child_consumed = 0;
            yaml_entry_t *submap = parse_map(&lines[i+1], count - i - 1,
                                               ln->indent, &child_consumed, err);
            if (submap) {
                child->children = submap->children;
                child->child_count = submap->child_count;
                free(submap->key);
                free(submap);
                i += child_consumed;
            }
        }

        map->children = (yaml_entry_t **)xrealloc(map->children,
            (map->child_count + 1) * sizeof(yaml_entry_t *));
        if (map->children)
            map->children[map->child_count++] = child;
        i++;
    }

    *consumed = i;
    return map;
}

/* ================================================================
 *  Public API
 * ================================================================ */

/* Flow-bracket balance: reject documents with an unclosed/mismatched { or [ outside
 * quotes, comments, and block scalars (those are content, not structure). */
static int yaml_brackets_balanced(const yaml_line_t *lines, size_t count, char **error_msg) {
    int stack[256], sp = 0;
    int in_dq = 0, in_sq = 0, in_comment = 0;
    int block_indent = -1;            /* -1 = not in a block scalar */
    for (size_t i = 0; i < count; i++) {
        const char *line = lines[i].line;
        int indent = 0;
        while (line[indent] == ' ' || line[indent] == '\t') indent++;
        if (block_indent >= 0) {      /* still inside block-scalar content: skip */
            if (indent <= block_indent) block_indent = -1;   /* dedent: block ended */
            else continue;                                        /* still inside: skip */
        }
        /* detect a block-scalar header: key: | / > / |- / >- / |+ / >+ (optionally commented) */
        const char *p = line;
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '-' && (p[1] == ' ' || p[1] == '\t')) p++;   /* list item dash */
        const char *colon = strchr(p, ':');
        if (colon) {
            const char *q = colon + 1;
            while (*q == ' ' || *q == '\t') q++;
            if (*q == '|' || *q == '>') {
                const char *r = q + 1;
                while (*r == '+' || *r == '-') r++;
                const char *s = r;
                while (*s == ' ' || *s == '\t') s++;
                if (*s == '#' || *s == '\0') {
                    block_indent = indent;   /* this line's indent is the block's */
                    continue;
                }
            }
        }
        /* scan the line, honoring quotes/comments and carrying quote state across lines */
        for (const char *c = line; *c; c++) {
            if (in_comment) break;                 /* comment to EOL */
            if (in_dq) {
                if (*c == '\\') { c++; continue; } /* escaped char */
                if (*c == '"') in_dq = 0;
                continue;
            }
            if (in_sq) {
                if (*c == '\'') {
                    if (c[1] == '\'') { c++; continue; }  /* doubled quote = escape */
                    in_sq = 0;
                }
                continue;
            }
            if (*c == '#') { in_comment = 1; break; }       /* comment to EOL */
            if (*c == '"') { in_dq = 1; continue; }
            if (*c == '\'') { in_sq = 1; continue; }
            if (*c == '{' || *c == '[') {
                if (sp < 256) stack[sp++] = (*c == '{');
                else if (error_msg) *error_msg = xstrdup("flow nesting too deep");
                continue;
            }
            if (*c == '}' || *c == ']') {
                if (sp == 0) { if (error_msg) *error_msg = xstrdup("unbalanced flow closer"); return 0; }
                int want = stack[--sp];
                if ((want && *c != '}') || (!want && *c != ']')) {
                    if (error_msg) *error_msg = xstrdup("mismatched flow brackets");
                    return 0;
                }
            }
        }
        in_comment = 0;   /* comment does not carry across lines */
    }
    if (sp != 0) {
        if (error_msg) *error_msg = xstrdup("unclosed flow collection");
        return 0;
    }
    return 1;
}

yaml_doc_t *yaml_parse(const char *input, char **error_msg) {
    oom_flag = false;
    if (!input) {
        if (error_msg) *error_msg = xstrdup("NULL input");
        return NULL;
    }

    /* utf-8-sig: a leading BOM is not part of the document. ruamel tolerates it; a reader that
     * keeps it puts a U+FEFF at the front of the first key. */
    if ((unsigned char)input[0] == 0xEF && (unsigned char)input[1] == 0xBB &&
        (unsigned char)input[2] == 0xBF)
        input += 3;

    yaml_lexer_t lx;
    lex_init(&lx, input);

    size_t cap = 64, count = 0;
    yaml_line_t *lines = (yaml_line_t *)xmalloc(cap * sizeof(yaml_line_t));
    if (!lines) return NULL;
    yaml_line_t ln;
    while (lex_next(&lx, &ln)) {
        if (count >= cap) {
            cap *= 2;
            yaml_line_t *nb = (yaml_line_t *)xrealloc(lines, cap * sizeof(yaml_line_t));
            if (!nb) { for (size_t i = 0; i < count; i++) line_free(&lines[i]); free(lines); return NULL; }
            lines = nb;
        }
        lines[count++] = ln;
    }

    /* reject unclosed/mismatched flow before parsing (the parser was lenient before). */
    if (!yaml_brackets_balanced(lines, count, error_msg)) {
        for (size_t i = 0; i < count; i++) line_free(&lines[i]);
        free(lines);
        return NULL;
    }

    yaml_doc_t *doc = (yaml_doc_t *)xmalloc(sizeof(yaml_doc_t));
    if (!doc) { for (size_t i = 0; i < count; i++) line_free(&lines[i]); free(lines); return NULL; }
    size_t consumed = 0;
    /* A BARE SCALAR document ("hello" on its own) has no mapping to parse: ruamel returns the
     * string itself. Detect it before parse_map, which would otherwise produce an empty map. */
    {
        size_t real = 0;
        const char *only = NULL;
        int has_key = 0;
        for (size_t i = 0; i < count; i++) {
            const char *t = lines[i].line;
            while (*t == ' ' || *t == '\t') t++;
            if (!*t || *t == '#') continue;
            real++;
            only = t;
            if (yaml_find_sep(lines[i].line)) has_key = 1;
        }
        if (real == 1 && only && !has_key) {
            doc->root = new_entry(NULL);
            if (!doc->root) { for (size_t i = 0; i < count; i++) line_free(&lines[i]); free(lines); free(doc); return NULL; }
            parse_inline(doc->root, only);
            for (size_t i = 0; i < count; i++) line_free(&lines[i]);
            free(lines);
            return doc;
        }
    }
    doc->root = parse_map(lines, count, -1, &consumed, error_msg);

    for (size_t i = 0; i < count; i++) line_free(&lines[i]);
    free(lines);

    if (!doc->root) { free(doc); return NULL; }
    return doc;
}

yaml_doc_t *yaml_parse_file(const char *path, char **error_msg) {
    oom_flag = false;
    FILE *f = fopen(path, "rb");
    if (!f) {
        if (error_msg) {
            char buf[256];
            snprintf(buf, sizeof(buf), "cannot open '%s'", path);
            *error_msg = xstrdup(buf);
        }
        return NULL;
    }
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz < 0) { fclose(f); return NULL; }
    char *buf = (char *)xmalloc((size_t)sz + 1);
    if (!buf) { fclose(f); return NULL; }
    size_t n = fread(buf, 1, (size_t)sz, f);
    (void)n;
    fclose(f);
    buf[sz] = '\0';
    yaml_doc_t *doc = yaml_parse(buf, error_msg);
    free(buf);
    return doc;
}

/* ================================================================
 *  Path navigation
 * ================================================================ */

static yaml_entry_t *navigate(const yaml_doc_t *doc, const char *path) {
    if (!doc || !doc->root || !path) return NULL;
    yaml_entry_t *e = doc->root;

    char *path_copy = xstrdup(path);
    if (!path_copy) return NULL;
    char *saveptr;
    char *tok = strtok_r(path_copy, ".", &saveptr);

    while (tok && e) {
        if (e->type != YVAL_MAP) { e = NULL; break; }
        yaml_entry_t *found = NULL;
        for (size_t i = 0; i < e->child_count; i++) {
            if (strcmp(e->children[i]->key, tok) == 0) { found = e->children[i]; break; }
        }
        e = found;
        tok = strtok_r(NULL, ".", &saveptr);
    }

    free(path_copy);
    return e;
}

const char *yaml_get_string(const yaml_doc_t *doc, const char *path) {
    yaml_entry_t *e = navigate(doc, path);
    if (!e || e->type != YVAL_STRING) return NULL;
    return e->str_val;
}

bool yaml_get_bool(const yaml_doc_t *doc, const char *path, bool def) {
    const char *s = yaml_get_string(doc, path);
    if (!s) return def;
    if (strcmp(s, "true") == 0 || strcmp(s, "yes") == 0 || strcmp(s, "on") == 0) return true;
    if (strcmp(s, "false") == 0 || strcmp(s, "no") == 0 || strcmp(s, "off") == 0) return false;
    return def;
}

int yaml_get_int(const yaml_doc_t *doc, const char *path, int def) {
    const char *s = yaml_get_string(doc, path);
    if (!s) return def;
    return (int)strtol(s, NULL, 10);
}

size_t yaml_list_count(const yaml_doc_t *doc, const char *path) {
    yaml_entry_t *e = navigate(doc, path);
    if (!e || e->type != YVAL_LIST) return 0;
    return e->item_count;
}

const char *yaml_list_get(const yaml_doc_t *doc, const char *path, size_t index) {
    yaml_entry_t *e = navigate(doc, path);
    if (!e || e->type != YVAL_LIST || index >= e->item_count) return NULL;
    if (e->items[index]->type != YVAL_STRING) return NULL;
    return e->items[index]->str_val;
}

void yaml_iterate(const yaml_doc_t *doc,
                  void (*fn)(const char *key, const char *value, void *user),
                  void *user)
{
    if (!doc || !doc->root || !fn) return;
    if (doc->root->type != YVAL_MAP) return;
    for (size_t i = 0; i < doc->root->child_count; i++) {
        yaml_entry_t *child = doc->root->children[i];
        if (child->type == YVAL_STRING)
            fn(child->key, child->str_val, user);
    }
}

char **yaml_map_keys(const yaml_doc_t *doc, const char *path, size_t *count) {
    if (count) *count = 0;
    if (!doc || !path) return NULL;
    yaml_entry_t *e = navigate(doc, path);
    if (!e || e->type != YVAL_MAP) return NULL;

    size_t n = e->child_count;
    char **keys = (char **)malloc(n * sizeof(char *));
    if (!keys) return NULL;

    size_t out = 0;
    for (size_t i = 0; i < n; i++) {
        if (e->children[i]->key) {
            keys[out] = strdup(e->children[i]->key);
            if (keys[out]) out++;
        }
    }

    if (out == 0) { free(keys); return NULL; }
    if (count) *count = out;
    return keys;
}

/* ─── YAML-to-JSON serialization ────────────────────── */

/* JSON-escape a string: returns malloc'd string with escaped quotes/backslash/control chars */
static char *json_escape_str(const char *s) {
    if (!s) return strdup("");
    size_t cap = strlen(s) * 2 + 3;
    char *out = (char *)malloc(cap);
    if (!out) return NULL;
    size_t pos = 0;
    out[pos++] = '"';
    for (const char *p = s; *p; p++) {
        unsigned char c = (unsigned char)*p;
        if (pos + 6 >= cap) {
            cap = cap * 2 + 16;
            char *tmp = (char *)realloc(out, cap);
            if (!tmp) { free(out); return NULL; }
            out = tmp;
        }
        switch (c) {
            case '"':  out[pos++] = '\\'; out[pos++] = '"'; break;
            case '\\': out[pos++] = '\\'; out[pos++] = '\\'; break;
            case '\n': out[pos++] = '\\'; out[pos++] = 'n'; break;
            case '\t': out[pos++] = '\\'; out[pos++] = 't'; break;
            case '\r': out[pos++] = '\\'; out[pos++] = 'r'; break;
            default:
                if (c < 0x20) {
                    snprintf(&out[pos], cap - pos, "\\u%04x", c);
                    pos += strlen(&out[pos]);
                } else {
                    out[pos++] = c;
                }
                break;
        }
    }
    out[pos++] = '"';
    out[pos] = '\0';
    return out;
}

/* Recursively serialize a YAML entry to a JSON string (malloc'd). */
/* ================================================================
 *  YAML 1.1 plain-scalar resolution
 *
 *  The reference loader is ruamel with version=(1,1), so a PLAIN scalar is typed by YAML 1.1
 *  rules -- and they are not what people expect: bare y/Y/n/N are BOOLEANS, 007 is octal 7, 08 is
 *  a STRING (invalid octal), 1:30 is sexagesimal 90, 1e3 is a float, 0o17 is a STRING. Only PLAIN
 *  scalars resolve; a quoted scalar is always a string (see the `quoted` flag above).
 *
 *  Verified against the LIVE reference over: true/True/TRUE yes/Yes/YES on/On/ON
 *  false/False/FALSE no/No/NO off/Off/OFF y/Y/n/N ~ null/Null/NULL "" 0 -0 +0 007 -07 08 0o7 0b101
 *  0x1f 1_000 1:30 1:30:30 .5 5. 1e3 1e+3 1.5e3 1.5e+3 .inf -.inf .nan 1_0.5 0.0 1,000 0xZZ yEs
 * ================================================================ */

static int yres_ieq(const char *s, const char *a) { return strcmp(s, a) == 0; }

/* bool: true|True|TRUE false|False|FALSE yes|Yes|YES no|No|NO on|On|ON off|Off|OFF y|Y|n|N */
static int yres_bool(const char *s, int *out) {
    static const char *T[] = {"true","True","TRUE","yes","Yes","YES","on","On","ON","y","Y",NULL};
    static const char *F[] = {"false","False","FALSE","no","No","NO","off","Off","OFF","n","N",NULL};
    for (int i = 0; T[i]; i++) if (yres_ieq(s, T[i])) { *out = 1; return 1; }
    for (int i = 0; F[i]; i++) if (yres_ieq(s, F[i])) { *out = 0; return 1; }
    return 0;
}

/* null: ~ null Null NULL "" */
static int yres_null(const char *s) {
    return *s == '\0' || yres_ieq(s, "~") || yres_ieq(s, "null") ||
           yres_ieq(s, "Null") || yres_ieq(s, "NULL");
}

/* Strip '_' separators into dst (YAML allows 1_000 and 1_0.5). */
static int yres_digits(const char *s, char *dst, size_t cap, int *had_us) {
    size_t o = 0;
    *had_us = 0;
    for (const char *p = s; *p; p++) {
        if (*p == '_') { *had_us = 1; continue; }
        if (o + 1 >= cap) return 0;
        dst[o++] = *p;
    }
    dst[o] = '\0';
    return 1;
}

/* int: [-+]?0b[0-1_]+ | [-+]?0[0-7_]+ | [-+]?[0-9_]+ | [-+]?0x[0-9a-fA-F_]+ | sexagesimal d+:d+ */
static int yres_int(const char *s, char *out, size_t cap) {
    const char *p = s;
    int neg = 0;
    if (*p == '-' || *p == '+') { neg = (*p == '-'); p++; }
    if (!*p) return 0;

    /* sexagesimal: digits(:digits)+ with every part < 60 except the first */
    if (strchr(p, ':')) {
        long long total = 0;
        const char *q = p;
        int parts = 0;
        while (*q) {
            long long v = 0;
            const char *ds = q;
            while (*q >= '0' && *q <= '9') { v = v * 10 + (*q - '0'); q++; }
            if (q == ds) return 0;
            if (parts > 0 && v >= 60) return 0;
            total = total * 60 + v;
            parts++;
            if (*q == ':') { q++; if (!*q) return 0; continue; }
            if (*q) return 0;      /* trailing junk */
            break;
        }
        if (parts < 2) return 0;
        snprintf(out, cap, "%lld", neg ? -total : total);
        return 1;
    }

    char buf[128];
    int had_us = 0;
    if (!yres_digits(p, buf, sizeof buf, &had_us)) return 0;
    const char *b = buf;
    int base = 10;
    if (b[0] == '0' && (b[1] == 'b' || b[1] == 'B')) { base = 2; b += 2; }
    else if (b[0] == '0' && (b[1] == 'x' || b[1] == 'X')) { base = 16; b += 2; }
    else if (b[0] == '0' && b[1]) { base = 8; b += 1; }
    if (!*b) {
        if (base != 10) return 0;      /* "0b" alone is not a number */
    }
    unsigned long long acc = 0;
    for (const char *q = b; *q; q++) {
        int d;
        if (*q >= '0' && *q <= '9') d = *q - '0';
        else if (*q >= 'a' && *q <= 'f') d = *q - 'a' + 10;
        else if (*q >= 'A' && *q <= 'F') d = *q - 'A' + 10;
        else return 0;
        if (d >= base) return 0;       /* 08: '8' is not an octal digit -> STRING */
        acc = acc * (unsigned long long)base + (unsigned long long)d;
    }
    snprintf(out, cap, "%s%llu", neg ? "-" : "", acc);
    return 1;
}

/* float: decimal with a dot, optional exponent; also [-+]?digits[eE][-+]?digits, .inf, .nan */
static int yres_float(const char *s, char *out, size_t cap) {
    const char *p = s;
    if (*p == '-' || *p == '+') p++;
    if (yres_ieq(p, ".inf") || yres_ieq(p, ".Inf") || yres_ieq(p, ".INF"))
        { snprintf(out, cap, "%s", (s[0] == '-') ? "-1e999" : "1e999"); return 1; }
    if (yres_ieq(p, ".nan") || yres_ieq(p, ".NaN") || yres_ieq(p, ".NAN"))
        { snprintf(out, cap, "null"); return 2; }   /* JSON has no NaN: json.dumps gives NaN */

    char buf[128];
    int had_us = 0;
    if (!yres_digits(p, buf, sizeof buf, &had_us)) return 0;
    const char *b = buf;
    int digits = 0, dots = 0;
    for (const char *q = b; *q; q++) {
        if (*q >= '0' && *q <= '9') digits++;
        else if (*q == '.' && dots == 0) dots++;
        else if (*q == 'e' || *q == 'E') {
            const char *ex = q + 1;
            if (*ex == '+' || *ex == '-') ex++;
            if (!*ex) return 0;
            for (const char *t = ex; *t; t++) if (*t < '0' || *t > '9') return 0;
            if (!digits) return 0;
            /* exponent with optional sign: 1e3 IS a float here (ruamel warns but accepts) */
            snprintf(out, cap, "%s%s", (s[0] == '-') ? "-" : "", b);
            return 1;
        }
        else return 0;
    }
    if (!digits) return 0;
    if (!dots) return 0;               /* plain integer: not a float */
    snprintf(out, cap, "%s%s", (s[0] == '-') ? "-" : "", b);
    return 1;
}

/* Resolve a PLAIN scalar to its JSON literal. Returns 0 when it stays a string. */
static int yres_plain(const char *s, char *out, size_t cap) {
    int b;
    if (!s) return 0;
    if (yres_bool(s, &b)) { snprintf(out, cap, "%s", b ? "true" : "false"); return 1; }
    if (yres_null(s)) { snprintf(out, cap, "null"); return 1; }
    if (yres_int(s, out, cap)) return 1;
    if (yres_float(s, out, cap)) return 1;
    return 0;
}

static char *yaml_entry_to_json(const yaml_entry_t *e) {
    if (!e) return strdup("null");

    switch (e->type) {
    case YVAL_STRING: {
        /* YAML scalar coercion (mirrors PyYAML's implicit resolver):
         * true/false/null map to JSON literals; canonical int/float forms
         * become JSON numbers; everything else stays a string. Without this
         * every `enabled: true` reached consumers as the STRING "true" and
         * every port/timeout as a string number. */
        const char *s = e->str_val ? e->str_val : "";
        /* A QUOTED scalar is a string no matter what it looks like: PyYAML resolves
         * implicitly only on PLAIN scalars, so 'true', "96000" and 'null' stay str. */
        if (e->quoted) return json_escape_str(s);
        {
            char lit[160];
            if (yres_plain(s, lit, sizeof lit)) return strdup(lit);
        }
        if (strcmp(s, "true") == 0 || strcmp(s, "True") == 0)
            return strdup("true");
        if (strcmp(s, "false") == 0 || strcmp(s, "False") == 0)
            return strdup("false");
        if (strcmp(s, "null") == 0 || strcmp(s, "~") == 0 || s[0] == '\0')
            return strdup("null");
        return json_escape_str(s);
    }

    case YVAL_LIST: {
        size_t cap = 256;
        char *out = (char *)malloc(cap);
        if (!out) return NULL;
        size_t pos = 0;
        out[pos++] = '[';
        for (size_t i = 0; i < e->item_count; i++) {
            if (i > 0) out[pos++] = ',';
            char *item_str = yaml_entry_to_json(e->items[i]);
            if (item_str) {
                size_t slen = strlen(item_str);
                if (pos + slen + 4 >= cap) {
                    cap = cap + slen + 32;
                    char *tmp = (char *)realloc(out, cap);
                    if (!tmp) { free(out); free(item_str); return NULL; }
                    out = tmp;
                }
                memcpy(out + pos, item_str, slen);
                pos += slen;
                free(item_str);
            }
        }
        out[pos++] = ']';
        out[pos] = '\0';
        return out;
    }

    case YVAL_MAP: {
        size_t cap = 256;
        char *out = (char *)malloc(cap);
        if (!out) return NULL;
        size_t pos = 0;
        out[pos++] = '{';
        for (size_t i = 0; i < e->child_count; i++) {
            if (i > 0) out[pos++] = ',';
            /* A plain KEY resolves too: "on:" is the boolean True in YAML 1.1, and json.dumps
             * prints it as "true" -- so the canonical TEXT is the faithful key. */
            char *key_str = NULL;
            {
                char lit[160];
                const char *k = e->children[i]->key ? e->children[i]->key : "";
                /* The JSON OBJECT needs a QUOTED key even when the YAML key resolved to a
                 * boolean or an integer: json.dumps({True: 1}) is {"true": 1}. Emitting the bare
                 * literal produced invalid JSON and every such document failed to load. */
                if (yres_plain(k, lit, sizeof lit)) key_str = json_escape_str(lit);
                else key_str = json_escape_str(k);
            }
            char *val_str = yaml_entry_to_json(e->children[i]);
            size_t klen = key_str ? strlen(key_str) : 0;
            size_t vlen = val_str ? strlen(val_str) : 0;
            if (pos + klen + vlen + 4 >= cap) {
                cap = cap + klen + vlen + 32;
                char *tmp = (char *)realloc(out, cap);
                if (!tmp) { free(out); free(key_str); free(val_str); return NULL; }
                out = tmp;
            }
            if (key_str) { memcpy(out + pos, key_str, klen); pos += klen; }
            out[pos++] = ':';
            if (val_str) { memcpy(out + pos, val_str, vlen); pos += vlen; }
            free(key_str);
            free(val_str);
        }
        out[pos++] = '}';
        out[pos] = '\0';
        return out;
    }
    }
    return strdup("null");
}

char *yaml_to_json_string(const yaml_doc_t *doc, const char *path) {
    if (!doc || !path) return NULL;
    yaml_entry_t *e = navigate(doc, path);
    if (!e) return NULL;
    return yaml_entry_to_json(e);
}

/* ─── Free memory ──────────────────────────────────── */

void yaml_free(yaml_doc_t *doc) {
    if (!doc) return;
    if (doc->root) free_entry(doc->root);
    free(doc);
}

/* ─── Multi-document support ─────────────────────────── */

yaml_doc_t **yaml_parse_multi(const char *input, size_t *count, char **error_msg) {
    if (count) *count = 0;
    if (!input) {
        if (error_msg) *error_msg = strdup("NULL input");
        return NULL;
    }

    /* Count documents by splitting on --- */
    size_t cap = 8, n = 0;
    yaml_doc_t **docs = (yaml_doc_t **)malloc(cap * sizeof(yaml_doc_t *));
    if (!docs) { if (error_msg) *error_msg = strdup("OOM"); return NULL; }

    const char *p = input;
    const char *doc_start = input;

    /* Skip leading whitespace before first doc */
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
    doc_start = p;

    while (*p) {
        /* Look for \n---\n or \n---$ or ^--- (document separator) */
        if ((p == input || *(p-1) == '\n') && p[0] == '-' && p[1] == '-' && p[2] == '-'
            && (p[3] == '\n' || p[3] == '\r' || p[3] == '\0'
                || p[3] == ' ' || p[3] == '\t')) {
            /* Parse document from doc_start to p */
            size_t doc_len = (size_t)(p - doc_start);
            /* Trim trailing whitespace */
            while (doc_len > 0 && (doc_start[doc_len-1] == ' ' ||
                   doc_start[doc_len-1] == '\t' || doc_start[doc_len-1] == '\n' ||
                   doc_start[doc_len-1] == '\r'))
                doc_len--;

            if (doc_len > 0) {
                char *doc_text = (char *)malloc(doc_len + 1);
                if (doc_text) {
                    memcpy(doc_text, doc_start, doc_len);
                    doc_text[doc_len] = '\0';
                    yaml_doc_t *doc = yaml_parse(doc_text, NULL);
                    free(doc_text);
                    if (doc) {
                        if (n >= cap) {
                            cap *= 2;
                            yaml_doc_t **new_docs = (yaml_doc_t **)realloc(docs, cap * sizeof(yaml_doc_t *));
                            if (!new_docs) { free(docs); return NULL; }
                            docs = new_docs;
                        }
                        docs[n++] = doc;
                    }
                }
            }

            /* Skip past --- and trailing newline */
            p += 3;
            while (*p == ' ' || *p == '\t') p++;
            if (*p == '\n') p++;
            else if (*p == '\r') { p++; if (*p == '\n') p++; }
            doc_start = p;
            continue;
        }
        p++;
    }

    /* Parse final document (after last --- or only doc) */
    const char *end = p;
    while (end > doc_start && (*(end-1) == ' ' || *(end-1) == '\t' ||
           *(end-1) == '\n' || *(end-1) == '\r'))
        end--;
    size_t final_len = (size_t)(end - doc_start);

    if (final_len > 0) {
        char *doc_text = (char *)malloc(final_len + 1);
        if (doc_text) {
            memcpy(doc_text, doc_start, final_len);
            doc_text[final_len] = '\0';
            yaml_doc_t *doc = yaml_parse(doc_text, NULL);
            free(doc_text);
            if (doc) {
                if (n >= cap) {
                    cap++;
                    yaml_doc_t **new_docs = (yaml_doc_t **)realloc(docs, cap * sizeof(yaml_doc_t *));
                    if (!new_docs) { free(docs); return NULL; }
                    docs = new_docs;
                }
                docs[n++] = doc;
            }
        }
    }

    if (n == 0) {
        free(docs);
        if (error_msg) *error_msg = strdup("No valid YAML documents found");
        return NULL;
    }

    if (count) *count = n;
    return docs;
}

/* ── Dumper ────────────────────────────────────────────────────────────────
 * PyYAML-compatible emission for the document shapes the product writes
 * (yaml.safe_dump(doc, sort_keys=False, default_flow_style=False)):
 *
 *   context_lengths:            <- mapping keys at column 0
 *     a: 1                      <- nested mapping indented 2
 *   a:                          <- a list under a key is INDENTLESS in PyYAML
 *   - x
 *
 * Scalars are plain unless they would change meaning: "x: y", "#hash", "- dash",
 * "123", "1.5", "true", "null", "" and anything with leading/trailing space are
 * single-quoted (internal ' doubled), which is what safe_dump does. NOTE: libjson has no
 * int/float distinction, so an integral double is emitted as an integer (1.0 -> 1); the
 * context-length cache only stores integers, and the gate avoids integral floats.
 */
static int yd_plain_ok(const char *s)
{
    if (!s || !*s) return 0;
    size_t n = strlen(s);
    if (s[0] == ' ' || s[n-1] == ' ') return 0;
    const char *bad_head = "-?:,[]{}#&*!|>'\"%@`";
    if (strchr(bad_head, s[0])) {
        /* "-dash" is fine; "- dash" and lone "-" are not. Same for "?" and ":". */
        if (s[0] == '-' || s[0] == '?' || s[0] == ':') {
            if (s[1] == '\0' || s[1] == ' ') return 0;
        } else {
            return 0;
        }
    }
    if (strstr(s, ": ") || strstr(s, " #")) return 0;
    if (s[n-1] == ':') return 0;
    for (const char *q = s; *q; q++) {
        unsigned char c = (unsigned char)*q;
        if (c < 0x20 || c == 0x7f || c >= 0x80) return 0;   /* non-ASCII is double-quoted */
    }
    /* Words that would be read back as something other than a string. */
    static const char *const reserved[] = {
        "true", "false", "yes", "no", "on", "off", "null", "~", "True", "False",
        "Yes", "No", "On", "Off", "Null", "NULL", "TRUE", "FALSE", NULL };
    for (size_t i = 0; reserved[i]; i++) if (strcmp(s, reserved[i]) == 0) return 0;
    /* Number-looking: leading digit/sign/dot with only numeric characters. */
    const char *q = s;
    if (*q == '-' || *q == '+') q++;
    int digits = 0, numeric = 1;
    for (const char *r = q; *r; r++) {
        if (*r >= '0' && *r <= '9') { digits = 1; continue; }
        if (*r == '.' || *r == 'e' || *r == 'E' || *r == 'x' || *r == '_' || *r == ':' ||
            (*r >= 'a' && *r <= 'f') || (*r >= 'A' && *r <= 'F') ||
            *r == '-' || *r == '+') continue;
        numeric = 0; break;
    }
    if (numeric && digits) return 0;
    return 1;
}

typedef struct { char *p; size_t n, cap; } yd_buf;

static void yd_put(yd_buf *b, const char *s, size_t n)
{
    if (b->n + n + 1 > b->cap) {
        size_t nc = b->cap ? b->cap : 256;
        while (nc < b->n + n + 1) nc *= 2;
        char *np = realloc(b->p, nc);
        if (!np) return;
        b->p = np; b->cap = nc;
    }
    memcpy(b->p + b->n, s, n);
    b->n += n;
    b->p[b->n] = '\0';
}

static void yd_indent(yd_buf *b, int n) { for (int i = 0; i < n; i++) yd_put(b, " ", 1); }

static void yd_scalar(yd_buf *b, const json_t *v)
{
    char tmp[64];
    switch (v->type) {
        case JSON_NULL: yd_put(b, "null", 4); return;
        case JSON_BOOL: yd_put(b, v->bool_val ? "true" : "false", v->bool_val ? 4 : 5); return;
        case JSON_NUMBER: {
            double d = v->num_val;
            if (d == (double)(long long)d) snprintf(tmp, sizeof tmp, "%lld", (long long)d);
            else snprintf(tmp, sizeof tmp, "%.17g", d);
            yd_put(b, tmp, strlen(tmp));
            return;
        }
        case JSON_STRING: {
            const char *s = v->str_val ? v->str_val : "";
            if (yd_plain_ok(s)) { yd_put(b, s, strlen(s)); return; }
            int nonascii = 0;
            for (const unsigned char *q = (const unsigned char *)s; *q; q++)
                if (*q >= 0x80) { nonascii = 1; break; }
            if (nonascii) {
                /* safe_dump(allow_unicode=False): double-quoted with \xNN / \uNNNN escapes. */
                yd_put(b, "\"", 1);
                for (const unsigned char *q = (const unsigned char *)s; *q; ) {
                    unsigned cp = 0;
                    int len = 1;
                    if (*q < 0x80) { cp = *q; }
                    else if ((*q & 0xE0) == 0xC0) { cp = *q & 0x1F; len = 2; }
                    else if ((*q & 0xF0) == 0xE0) { cp = *q & 0x0F; len = 3; }
                    else { cp = *q & 0x07; len = 4; }
                    for (int k = 1; k < len && q[k]; k++) cp = (cp << 6) | (q[k] & 0x3F);
                    char esc[16];
                    if (cp == '"' ) { yd_put(b, "\\\"", 2); q += len; continue; }
                    if (cp == '\\') { yd_put(b, "\\\\", 2); q += len; continue; }
                    if (cp < 0x80) { yd_put(b, (const char *)q, (size_t)len); q += len; continue; }
                    if (cp < 0x100) snprintf(esc, sizeof esc, "\\x%02X", cp);
                    else if (cp < 0x10000) snprintf(esc, sizeof esc, "\\u%04X", cp);
                    else snprintf(esc, sizeof esc, "\\U%08X", cp);
                    yd_put(b, esc, strlen(esc));
                    q += len;
                }
                yd_put(b, "\"", 1);
                return;
            }
            yd_put(b, "'", 1);
            for (const char *q = s; *q; q++) {
                if (*q == '\'') yd_put(b, "''", 2);
                else yd_put(b, q, 1);
            }
            yd_put(b, "'", 1);
            return;
        }
        default: yd_put(b, "null", 4); return;
    }
}

static void yd_block(yd_buf *b, const json_t *v, int indent, int suppress_first);
static void yd_sequence(yd_buf *b, const json_t *v, int indent, int suppress_first);

/* Emit a mapping. `suppress_first` skips the indentation of the FIRST line, which is how a
 * mapping becomes a sequence item ("- b: 1" with the remaining keys at indent+2). */
static void yd_mapping(yd_buf *b, const json_t *v, int indent, int suppress_first)
{
    if (v->c.count == 0) { yd_put(b, "{}", 2); return; }
    for (size_t i = 0; i < v->c.count; i++) {
        if (i > 0 || !suppress_first) yd_indent(b, indent);
        json_t key;
        memset(&key, 0, sizeof key);
        key.type = JSON_STRING;
        key.str_val = (char *)v->c.keys[i];
        yd_scalar(b, &key);
        yd_put(b, ":", 1);
        json_t *child = v->c.items[i];
        if (child && child->type == JSON_OBJECT && child->c.count > 0) {
            yd_put(b, "\n", 1);
            yd_mapping(b, child, indent + 2, 0);
        } else if (child && child->type == JSON_ARRAY && child->c.count > 0) {
            /* PyYAML default_flow_style=False emits sequences INDENTLESS. */
            yd_put(b, "\n", 1);
            yd_sequence(b, child, indent, 0);
        } else {
            yd_put(b, " ", 1);
            yd_block(b, child, indent + 2, 0);
            yd_put(b, "\n", 1);
        }
    }
}

/* Emit a sequence. A nested container item starts ON the dash line ("- - 1", "- b: 1"). */
static void yd_sequence(yd_buf *b, const json_t *v, int indent, int suppress_first)
{
    if (v->c.count == 0) { yd_put(b, "[]", 2); return; }
    for (size_t i = 0; i < v->c.count; i++) {
        if (i > 0 || !suppress_first) yd_indent(b, indent);
        yd_put(b, "- ", 2);
        json_t *child = v->c.items[i];
        if (child && child->type == JSON_OBJECT && child->c.count > 0) {
            yd_mapping(b, child, indent + 2, 1);
        } else if (child && child->type == JSON_ARRAY && child->c.count > 0) {
            yd_sequence(b, child, indent + 2, 1);
        } else {
            yd_block(b, child, indent + 2, 0);
            yd_put(b, "\n", 1);
        }
    }
}

static void yd_block(yd_buf *b, const json_t *v, int indent, int suppress_first)
{
    if (!v) { yd_put(b, "null", 4); return; }
    if (v->type == JSON_OBJECT) yd_mapping(b, v, indent, suppress_first);
    else if (v->type == JSON_ARRAY) yd_sequence(b, v, indent, suppress_first);
    else yd_scalar(b, v);
}

/* Returns malloc'd YAML text ("" when the document is null/undefined), or NULL on OOM. */
char *yaml_dump_json(const json_t *doc)
{
    yd_buf b = { NULL, 0, 0 };
    yd_put(&b, "", 0);
    if (!b.p) return NULL;
    if (!doc || doc->type == JSON_NULL) { return b.p; }
    yd_block(&b, doc, 0, 0);
    if (b.n == 0 || b.p[b.n-1] != '\n') yd_put(&b, "\n", 1);
    return b.p;
}
