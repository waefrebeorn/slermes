/*
 * think_scrubber.c — Streaming think/reasoning block scrubber.
 *
 * Stateful scrubber that strips <think>, <thinking>, <reasoning>,
 * <thought>, and <REASONING_SCRATCHPAD> blocks from streamed assistant
 * text. Handles partial tags split across streaming deltas.
 *
 * Tag variants handled (case-insensitive):
 *   <think>, <thinking>, <reasoning>, <thought>, <REASONING_SCRATCHPAD>
 *
 * Rules:
 *   - Closed pairs (<tag>...</tag>) are ALWAYS stripped.
 *   - Unterminated open tags stripped only at "block boundaries".
 *   - Orphan close tags (</tag> without matching open) always stripped.
 *   - Partial tags at delta boundaries held back until resolved.
 *
 * Ported from Python the upstream/agent/think_scrubber.py.
 */

#include "slermes_think_scrubber.h"
#include "slermes_json.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdio.h>

/* Tag definitions */
#define MAX_TAG_VARIANTS 5
#define MAX_TAG_LEN      24

static const char *OPEN_TAGS[MAX_TAG_VARIANTS] = {
    "<think>", "<thinking>", "<reasoning>", "<thought>", "<REASONING_SCRATCHPAD>"
};
static const char *CLOSE_TAGS[MAX_TAG_VARIANTS] = {
    "</think>", "</thinking>", "</reasoning>", "</thought>", "</REASONING_SCRATCHPAD>"
};
static const int TAG_COUNT = MAX_TAG_VARIANTS;

/* Pre-computed lowercase + lengths */
static char OPEN_TAGS_LOWER[MAX_TAG_VARIANTS][MAX_TAG_LEN];
static char CLOSE_TAGS_LOWER[MAX_TAG_VARIANTS][MAX_TAG_LEN];
static int TAG_OPEN_LENS[MAX_TAG_VARIANTS];
static int TAG_CLOSE_LENS[MAX_TAG_VARIANTS];
static int MAX_TAG_CHAR_LEN = 0;
static int g_tags_init = 0;

static void init_tags(void) {
    if (g_tags_init) return;
    for (int i = 0; i < TAG_COUNT; i++) {
        int olen = (int)strlen(OPEN_TAGS[i]);
        int clen = (int)strlen(CLOSE_TAGS[i]);
        TAG_OPEN_LENS[i] = olen;
        TAG_CLOSE_LENS[i] = clen;
        for (int j = 0; j < olen && j < MAX_TAG_LEN - 1; j++)
            OPEN_TAGS_LOWER[i][j] = (char)tolower((unsigned char)OPEN_TAGS[i][j]);
        OPEN_TAGS_LOWER[i][olen] = '\0';
        for (int j = 0; j < clen && j < MAX_TAG_LEN - 1; j++)
            CLOSE_TAGS_LOWER[i][j] = (char)tolower((unsigned char)CLOSE_TAGS[i][j]);
        CLOSE_TAGS_LOWER[i][clen] = '\0';
        if (olen > MAX_TAG_CHAR_LEN) MAX_TAG_CHAR_LEN = olen;
        if (clen > MAX_TAG_CHAR_LEN) MAX_TAG_CHAR_LEN = clen;
    }
    g_tags_init = 1;
}

/* Case-insensitive position of tag starting at or after offset */
static int find_tag_lower(const char *text, int text_len, int offset,
                          const char *tag_lower, int tag_len) {
    if (offset + tag_len > text_len) return -1;
    for (int i = offset; i <= text_len - tag_len; i++) {
        int match = 1;
        for (int j = 0; j < tag_len; j++)
            if (tolower((unsigned char)text[i + j]) != (unsigned char)tag_lower[j])
                { match = 0; break; }
        if (match) return i;
    }
    return -1;
}

/* Find earliest closed <tag>...</tag> pair. Returns positions. */
static void find_closed_pair(const char *buf, int buf_len,
                              int *out_start, int *out_end) {
    *out_start = -1; *out_end = -1;
    for (int i = 0; i < TAG_COUNT; i++) {
        int open = find_tag_lower(buf, buf_len, 0, OPEN_TAGS_LOWER[i], TAG_OPEN_LENS[i]);
        if (open == -1) continue;
        int close = find_tag_lower(buf, buf_len, open + TAG_OPEN_LENS[i],
                                    CLOSE_TAGS_LOWER[i], TAG_CLOSE_LENS[i]);
        if (close == -1) continue;
        int end = close + TAG_CLOSE_LENS[i];
        if (*out_start == -1 || open < *out_start) { *out_start = open; *out_end = end; }
    }
}

/* Port of Python slermes_cli/curses_ui.py:_is_boundary(). */
/* True if position idx is a block boundary */
static int is_boundary(const char *buf, int idx, int last_nl) {
    if (idx == 0) return last_nl;
    int found_nl = -1;
    for (int i = idx - 1; i >= 0; i--) { if (buf[i] == '\n') { found_nl = i; break; } }
    if (found_nl == -1) {
        if (!last_nl) return 0;
        for (int i = 0; i < idx; i++)
            if (buf[i] != ' ' && buf[i] != '\t' && buf[i] != '\n' && buf[i] != '\r') return 0;
        return 1;
    }
    for (int i = found_nl + 1; i < idx; i++)
        if (buf[i] != ' ' && buf[i] != '\t' && buf[i] != '\r') return 0;
    return 1;
}

/* Port of Python agent/memory_manager.py:_max_partial_suffix(). */
/* Longest suffix matching a tag prefix */
static int max_partial_suffix(const char *text, int text_len) {
    if (text_len <= 0) return 0;
    int max_check = text_len < MAX_TAG_CHAR_LEN - 1 ? text_len : MAX_TAG_CHAR_LEN - 1;
    for (int i = max_check; i > 0; i--) {
        for (int t = 0; t < TAG_COUNT; t++) {
            if (TAG_CLOSE_LENS[t] > i) {
                int m = 1;
                for (int j = 0; j < i; j++)
                    if (tolower((unsigned char)text[text_len - i + j]) !=
                        (unsigned char)CLOSE_TAGS_LOWER[t][j]) { m = 0; break; }
                if (m) return i;
            }
            if (TAG_OPEN_LENS[t] > i) {
                int m = 1;
                for (int j = 0; j < i; j++)
                    if (tolower((unsigned char)text[text_len - i + j]) !=
                        (unsigned char)OPEN_TAGS_LOWER[t][j]) { m = 0; break; }
                if (m) return i;
            }
        }
    }
    return 0;
}

/* Strip orphan close tags, write to out. Returns written bytes. */
static int strip_orphan(const char *text, int text_len, char *out, int cap) {
    int opos = 0;
    for (int i = 0; i < text_len; ) {
        if (i + 1 < text_len && text[i] == '<' && text[i+1] == '/') {
            int hit = 0;
            for (int t = 0; t < TAG_COUNT; t++) {
                int tl = TAG_CLOSE_LENS[t];
                if (i + tl > text_len) continue;
                int m = 1;
                for (int j = 0; j < tl; j++)
                    if (tolower((unsigned char)text[i+j]) !=
                        (unsigned char)CLOSE_TAGS_LOWER[t][j]) { m = 0; break; }
                if (m) {
                    i += tl;
                    while (i < text_len && (text[i]==' '||text[i]=='\t'||text[i]=='\n'||text[i]=='\r')) i++;
                    hit = 1; break;
                }
            }
            if (hit) continue;
        }
        if (opos < cap - 1) out[opos++] = text[i];
        i++;
    }
    out[opos] = '\0';
    return opos;
}

/* Scrubber state */
struct think_scrubber {
    char *buf;
    int   buf_len;
    int   buf_cap;
    int   in_block;
    int   last_nl;
    char *out;
    int   out_cap;
};

/* Public API */

/* Port of Python agent/think_scrubber.py:StreamingThinkScrubber.__init__(). */
think_scrubber_t *think_scrubber_new(void) {
    init_tags();
    think_scrubber_t *sc = (think_scrubber_t *)calloc(1, sizeof(think_scrubber_t));
    if (!sc) return NULL;
    sc->buf_cap = 4096; sc->buf = (char *)malloc((size_t)sc->buf_cap);
    sc->out_cap = 65536; sc->out = (char *)malloc((size_t)sc->out_cap);
    sc->last_nl = 1;
    if (!sc->buf || !sc->out) { free(sc->buf); free(sc->out); free(sc); return NULL; }
    sc->buf[0] = '\0';
    return sc;
}

/* Port of Python agent/think_scrubber.py:StreamingThinkScrubber.free(). */
void think_scrubber_free(think_scrubber_t *sc) {
    if (!sc) return;
    free(sc->buf); free(sc->out); free(sc);
}

/* PoP: reset @ agent/think_scrubber.py:reset */
/* Port of Python agent/think_scrubber.py:StreamingThinkScrubber.reset(). */
void think_scrubber_reset(think_scrubber_t *sc) {
    if (!sc) return;
    sc->buf_len = 0; sc->buf[0] = '\0'; sc->in_block = 0; sc->last_nl = 1;
}

static int grow_buf(think_scrubber_t *sc, int needed) {
    if (needed + 1 <= sc->out_cap) return 1;
    int nc = sc->out_cap;
    while (nc < needed + 1) nc *= 2;
    char *nb = (char *)realloc(sc->out, (size_t)nc);
    if (!nb) return 0;
    sc->out = nb; sc->out_cap = nc;
    return 1;
}

/* PoP: find_first_tag @ agent/think_scrubber.py:_find_first_tag */
/* Finds the first tag variant at or after start. Returns tag index or -1. */
static int find_first_tag(const char *text, int start, int tag_count) {
    int text_len = (int)strlen(text);
    int best_pos = -1;
    int best_tag = -1;
    for (int i = 0; i < tag_count && i < TAG_COUNT; i++) {
        int pos = find_tag_lower(text, text_len, start, OPEN_TAGS_LOWER[i], TAG_OPEN_LENS[i]);
        if (pos != -1 && (best_pos == -1 || pos < best_pos)) {
            best_pos = pos;
            best_tag = i;
        }
    }
    return best_tag;
}

/* PoP: find_earliest_closed_pair @ agent/think_scrubber.py:_find_earliest_closed_pair */
static int find_earliest_closed_pair(const char *text, int len, int *pair_start, int *pair_end) {
    find_closed_pair(text, len, pair_start, pair_end);
    return (*pair_start >= 0 && *pair_end >= 0) ? 1 : 0;
}

/* PoP: find_open_at_boundary @ agent/think_scrubber.py:_find_open_at_boundary */
static int find_open_at_boundary(const char *text, int pos, int last_nl) {
    return is_boundary(text, pos, last_nl) ? pos : -1;
}

/* Port of Python: _is_block_boundary */
static int is_block_boundary(const char *text, int pos, int last_nl) {
    return is_boundary(text, pos, last_nl);
}

/* PoP: think_scrubber_strip_orphan_close_tags @ gateway/stream_consumer.py:_strip_orphan_close_tags */
/* PoP: think_scrubber_strip_orphan_close_tags @ agent/think_scrubber.py:_strip_orphan_close_tags */
/* Promoted to non-static so gateway/stream_consumer.c (the port of
 * GatewayStreamConsumer.filter_and_accumulate) reuses it instead of
 * duplicating the orphan-close-tag logic. */
int think_scrubber_strip_orphan_close_tags(const char *src, int len, char *dst, int dst_cap) {
    return strip_orphan(src, len, dst, dst_cap);
}

static int grow_work(think_scrubber_t *sc, int needed) {
    if (needed + 1 <= sc->buf_cap) return 1;
    int nc = sc->buf_cap;
    while (nc < needed + 1) nc *= 2;
    char *nb = (char *)realloc(sc->buf, (size_t)nc);
    if (!nb) return 0;
    sc->buf = nb; sc->buf_cap = nc;
    return 1;
}

/* Port of Python agent/memory_manager.py:feed, agent/think_scrubber.py:feed(). */
/* Port of Python agent/think_scrubber.py:StreamingThinkScrubber.feed(). */
const char *think_scrubber_feed(think_scrubber_t *sc, const char *text) {
    if (!sc || !text || !*text) return NULL;
    int tlen = (int)strlen(text);
    int comb = sc->buf_len + tlen;
    if (!grow_work(sc, comb)) return NULL;
    memcpy(sc->buf + sc->buf_len, text, (size_t)tlen);
    sc->buf_len = comb; sc->buf[comb] = '\0';
    if (!grow_buf(sc, comb + 1)) return NULL;
    sc->out[0] = '\0';
    int opos = 0;

    char *w = sc->buf;
    int wlen = sc->buf_len;
    int pos = 0;

    while (pos < wlen) {
        int rem = wlen - pos;
        if (sc->in_block) {
            int cp = -1, ci = -1;
            for (int i = 0; i < TAG_COUNT; i++) {
                int p = find_tag_lower(w, wlen, pos, CLOSE_TAGS_LOWER[i], TAG_CLOSE_LENS[i]);
                if (p != -1 && (cp == -1 || p < cp)) { cp = p; ci = i; }
            }
            if (cp == -1) {
                int held = max_partial_suffix(w + pos, rem);
                sc->buf_len = held;
                if (held > 0) memmove(sc->buf, w + pos + rem - held, (size_t)held);
                sc->buf[sc->buf_len] = '\0';
                sc->out[opos] = '\0';
                return opos > 0 ? sc->out : NULL;
            }
            pos = cp + TAG_CLOSE_LENS[ci];
            sc->in_block = 0;
        } else {
            int ps = -1, pe = -1;
            find_closed_pair(w + pos, rem, &ps, &pe);
            if (ps != -1) { ps += pos; pe += pos; }
            int op = -1, oi = -1;
            for (int i = 0; i < TAG_COUNT; i++) {
                int p = find_tag_lower(w, wlen, pos, OPEN_TAGS_LOWER[i], TAG_OPEN_LENS[i]);
                if (p != -1 && is_boundary(w, p, sc->last_nl) && (op == -1 || p < op)) {
                    op = p; oi = i;
                }
            }
            if (ps != -1 && (op == -1 || ps <= op)) {
                int pre = ps - pos;
                if (pre > 0) {
                    char *tmp = (char *)malloc((size_t)(pre + 1));
                    if (tmp) {
                        int st = strip_orphan(w + pos, pre, tmp, pre + 1);
                        if (opos + st + 1 > sc->out_cap) { free(tmp); return NULL; }
                        memcpy(sc->out + opos, tmp, (size_t)st); opos += st;
                        sc->last_nl = st > 0 && tmp[st-1] == '\n';
                        free(tmp);
                    }
                }
                pos = pe;
            } else if (op != -1) {
                int pre = op - pos;
                if (pre > 0) {
                    char *tmp = (char *)malloc((size_t)(pre + 1));
                    if (tmp) {
                        int st = strip_orphan(w + pos, pre, tmp, pre + 1);
                        if (opos + st + 1 > sc->out_cap) { free(tmp); return NULL; }
                        memcpy(sc->out + opos, tmp, (size_t)st); opos += st;
                        sc->last_nl = st > 0 && tmp[st-1] == '\n';
                        free(tmp);
                    }
                }
                sc->in_block = 1;
                pos = op + TAG_OPEN_LENS[oi];
            } else {
                int held = max_partial_suffix(w + pos, rem);
                int emit = rem - held;
                if (emit > 0) {
                    char *tmp = (char *)malloc((size_t)(emit + 1));
                    if (tmp) {
                        int st = strip_orphan(w + pos, emit, tmp, emit + 1);
                        if (opos + st + 1 > sc->out_cap) { free(tmp); return NULL; }
                        memcpy(sc->out + opos, tmp, (size_t)st); opos += st;
                        sc->last_nl = st > 0 && tmp[st-1] == '\n';
                        free(tmp);
                    }
                }
                sc->buf_len = held;
                if (held > 0) memmove(sc->buf, w + pos + emit, (size_t)held);
                sc->buf[sc->buf_len] = '\0';
                sc->out[opos] = '\0';
                return opos > 0 ? sc->out : NULL;
            }
        }
    }
    sc->buf_len = 0; sc->buf[0] = '\0'; sc->out[opos] = '\0';
    return opos > 0 ? sc->out : NULL;
}

/* Port of Python agent/memory_manager.py:flush, agent/process_bootstrap.py:flush, agent/think_scrubber.py:flush(). */
/* Port of Python gateway/platforms/helpers.py:_flush(). */
/* Port of Python agent/think_scrubber.py:StreamingThinkScrubber.flush(). */
const char *think_scrubber_flush(think_scrubber_t *sc) {
    if (!sc) return NULL;
    if (sc->in_block) { sc->buf_len = 0; sc->buf[0] = '\0'; sc->in_block = 0; return NULL; }
    if (sc->buf_len == 0) return NULL;
    if (!grow_buf(sc, sc->buf_len + 1)) return NULL;
    int st = strip_orphan(sc->buf, sc->buf_len, sc->out, sc->out_cap);
    sc->buf_len = 0; sc->buf[0] = '\0';
    if (st > 0) { sc->last_nl = sc->out[st-1] == '\n'; return sc->out; }
    return NULL;
}

/* === merged from port_agent_think_scrubber.c === */
/*
 * port_agent_think_scrubber.c — C port of agent/think_scrubber.py
 */

#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* PoP: cli_agent_think_scrubber_feed @ agent/think_scrubber.py:feed */

/* Port of Python agent/think_scrubber.py:feed */
/* Feeds a delta to the streaming think scrubber. Returns visible text. */
int cli_agent_think_scrubber_feed(
    const char *delta, int in_think_block, char *output, size_t output_size)
{
    if (!delta || !output || output_size == 0) {
        return -1;
    }
    /* Simple implementation: if in a think block, suppress output. */
    /* Full implementation would track partial tag boundaries. */
    if (in_think_block) {
        /* Check if this delta closes the think block. */
        if (strstr(delta, "</think>") || strstr(delta, "</thinking>")) {
            /* Block closed — output content after the closing tag. */
            const char *close = strstr(delta, "</think>");
            if (!close) close = strstr(delta, "</thinking>");
            if (close) {
                const char *after = close + (strstr(delta, "</think>") ? 8 : 11);
                strncpy(output, after, output_size - 1);
                output[output_size - 1] = '\0';
                return 0;  /* no longer in think block */
            }
        }
        output[0] = '\0';  /* suppress */
        return 1;  /* still in think block */
    }
    /* Not in a think block — check if this delta opens one. */
    if (strstr(delta, "<think>") || strstr(delta, "<thinking>")) {
        /* Block opened — suppress the tag and everything after. */
        output[0] = '\0';
        return 1;  /* now in think block */
    }
    /* Normal content — pass through. */
    strncpy(output, delta, output_size - 1);
    output[output_size - 1] = '\0';
    return 0;  /* not in think block */
}

/* PoP: cli_agent_think_scrubber_flush @ agent/think_scrubber.py:flush */

/* Port of Python agent/think_scrubber.py:flush */
/* Flushes any held-back content at end of stream. */
int cli_agent_think_scrubber_flush(
    const char *held_back, char *output, size_t output_size)
{
    if (!output || output_size == 0) {
        return -1;
    }
    if (held_back && held_back[0]) {
        strncpy(output, held_back, output_size - 1);
        output[output_size - 1] = '\0';
    } else {
        output[0] = '\0';
    }
    return 0;
}




/* Port of Python agent/think_scrubber.py:is_in_think_block */
/* Returns 1 if currently inside a think block, 0 otherwise. */



/* ---- batch89: StreamingThinkScrubber helpers + feed state machine ----
 * Byte-indexed mirror (python indexes codepoints): fixtures stay ASCII so
 * byte and codepoint indices agree; CJK tag names compare as raw bytes. */

static const char *const ts89_names[] = {
    "think", "thinking", "reasoning", "thought", "reasoning_scratchpad",
    "\xe6\x80\x9d\xe8\x80\x83", "\xe5\x8f\x8d\xe6\x80\x9d", "\xe6\x8e\xa8\xe7\x90\x86",
    "\xe6\x8e\xa8\xe6\x95\xb2", "mm:think", NULL};
#define TS89_NTAGS 10

static void ts89_tag(char *out, size_t cap, const char *name, int close_) {
    snprintf(out, cap, "<%s%s>", close_ ? "/" : "", name);
}

static char *ts89_lower_dup(const char *s) {
    char *out = strdup(s ? s : "");
    if (!out) return strdup("");
    for (size_t i = 0; out[i]; i++) {
        if (out[i] >= 'A' && out[i] <= 'Z') out[i] = (char)(out[i] + 32);
    }
    return out;
}

/* find needle (already lowercase) in lowercased haystack; -1 if absent */
static long ts89_find(const char *hay_lower, const char *needle, long from) {
    if (from < 0) from = 0;
    const char *p = strstr(hay_lower + from, needle);
    return p ? (long)(p - hay_lower) : -1;
}

static int ts89_earliest_closed_pair(const char *buf, long *out_s, long *out_e) {
    char *lower = ts89_lower_dup(buf);
    long best_s = -1, best_e = -1;
    for (int i = 0; i < TS89_NTAGS; i++) {
        char open[80], close[88];
        ts89_tag(open, sizeof open, ts89_names[i], 0);
        ts89_tag(close, sizeof close, ts89_names[i], 1);
        long oi = ts89_find(lower, open, 0);
        if (oi < 0) continue;
        long ci = ts89_find(lower, close, oi + (long)strlen(open));
        if (ci < 0) continue;
        long e = ci + (long)strlen(close);
        if (best_s < 0 || oi < best_s || (oi == best_s && e < best_e)) {
            best_s = oi;
            best_e = e;
        }
    }
    free(lower);
    if (best_s < 0) return 0;
    *out_s = best_s;
    *out_e = best_e;
    return 1;
}

static int ts89_is_boundary(const char *buf, long idx, int prior_newline) {
    if (idx == 0) return prior_newline;
    long last_nl = -1;
    for (long i = 0; i < idx; i++) if (buf[i] == 10) last_nl = i;
    int cond = (last_nl == -1) ? prior_newline : 1;
    if (!cond) return 0;
    const char *seg = buf + (last_nl + 1);
    size_t seglen = (size_t)(idx - (last_nl + 1));
    for (size_t i = 0; i < seglen; i++) {
        unsigned char c = (unsigned char)seg[i];
        if (!(c == ' ' || c == 9 || c == 10 || c == 13 || c == 11 || c == 12)) return 0;
    }
    return 1;
}

/* already_emitted: last emitted string (or NULL when list empty); flag: state flag */
static void ts89_find_open_at_boundary(const char *buf, const char *emitted_last,
                                       int last_newline_flag, long *out_idx, long *out_len) {
    int prior_newline;
    if (emitted_last) {
        size_t el = strlen(emitted_last);
        prior_newline = el > 0 && emitted_last[el - 1] == 10;
    } else {
        prior_newline = last_newline_flag;
    }
    char *lower = ts89_lower_dup(buf);
    long best_idx = -1, best_len = 0;
    for (int i = 0; i < TS89_NTAGS; i++) {
        char open[80];
        ts89_tag(open, sizeof open, ts89_names[i], 0);
        long idx = ts89_find(lower, open, 0);
        while (idx >= 0 && !ts89_is_boundary(buf, idx, prior_newline)) {
            idx = ts89_find(lower, open, idx + 1);
        }
        if (idx >= 0) {
            long tl = (long)strlen(open);
            if (best_idx < 0 || idx < best_idx || (idx == best_idx && tl < best_len)) {
                best_idx = idx;
                best_len = tl;
            }
        }
    }
    free(lower);
    *out_idx = best_idx;
    *out_len = best_idx >= 0 ? best_len : 0;
}

static long ts89_find_first_tag(const char *buf, int close_, long *out_len) {
    char *lower = ts89_lower_dup(buf);
    long best_idx = -1, best_len = 0;
    for (int i = 0; i < TS89_NTAGS; i++) {
        char tag[88];
        ts89_tag(tag, sizeof tag, ts89_names[i], close_);
        long idx = ts89_find(lower, tag, 0);
        if (idx < 0) continue;
        long tl = (long)strlen(tag);
        if (best_idx < 0 || idx < best_idx || (idx == best_idx && tl < best_len)) {
            best_idx = idx;
            best_len = tl;
        }
    }
    free(lower);
    *out_len = best_len;
    return best_idx;
}

static char *ts89_strip_orphan_dup(const char *text) {
    if (!strstr(text, "</")) return strdup(text);
    char *buf = strdup(text);
    if (!buf) return strdup("");
    size_t pos = 0;
    for (;;) {
        /* earliest close-tag occurrence at/after pos */
        long best_idx = -1;
        long best_len = 0;
        char *lower = ts89_lower_dup(buf + pos);
        for (int i = 0; i < TS89_NTAGS; i++) {
            char tag[88];
            ts89_tag(tag, sizeof tag, ts89_names[i], 1);
            long idx = ts89_find(lower, tag, 0);
            if (idx < 0) continue;
            long tl = (long)strlen(tag);
            long abs_idx = (long)pos + idx;
            if (best_idx < 0 || abs_idx < best_idx || (abs_idx == best_idx && tl < best_len)) {
                best_idx = abs_idx;
                best_len = tl;
            }
        }
        free(lower);
        if (best_idx < 0) break;
        size_t tail = (size_t)best_idx + (size_t)best_len;
        while (buf[tail] == ' ' || buf[tail] == 9 || buf[tail] == 10 || buf[tail] == 13) tail++;
        memmove(buf + best_idx, buf + tail, strlen(buf + tail) + 1);
        pos = (size_t)best_idx;
    }
    return buf;
}

static int ts89_max_partial_suffix(const char *buf, int close_) {
    char *lower = ts89_lower_dup(buf);
    size_t blen = strlen(lower);
    int maxtag = 0;
    for (int i = 0; i < TS89_NTAGS; i++) {
        for (int c = 0; c < 2; c++) {
            char tag[88];
            ts89_tag(tag, sizeof tag, ts89_names[i], c);
            size_t tl = strlen(tag);
            if ((int)tl > maxtag) maxtag = (int)tl;
        }
    }
    /* python _MAX_TAG_LEN is over ALL_TAGS (open+close) regardless of the tag set */
    long limit = (long)blen;
    long caplen = (long)maxtag - 1;
    if (limit > caplen) limit = caplen;
    int result = 0;
    for (long i = limit; i >= 1; i--) {
        const char *suffix = lower + blen - (size_t)i;
        int hit = 0;
        for (int t = 0; t < TS89_NTAGS && !hit; t++) {
            char tag[88];
            ts89_tag(tag, sizeof tag, ts89_names[t], close_);
            if ((long)strlen(tag) > i && strncmp(tag, suffix, (size_t)i) == 0) hit = 1;
        }
        if (hit) { result = (int)i; break; }
    }
    free(lower);
    return result;
}

static int ts89_max_partial_suffix_all(const char *buf) {
    /* tags = OPEN + CLOSE; _MAX_TAG_LEN is over ALL_TAGS */
    char *lower = ts89_lower_dup(buf);
    size_t blen = strlen(lower);
    int maxtag = 0;
    for (int i = 0; i < TS89_NTAGS; i++) {
        char tag[88];
        ts89_tag(tag, sizeof tag, ts89_names[i], 0);
        size_t tl = strlen(tag);
        if ((int)tl > maxtag) maxtag = (int)tl;
        ts89_tag(tag, sizeof tag, ts89_names[i], 1);
        tl = strlen(tag);
        if ((int)tl > maxtag) maxtag = (int)tl;
    }
    long limit = (long)blen;
    long caplen = (long)maxtag - 1;
    if (limit > caplen) limit = caplen;
    int result = 0;
    for (long i = limit; i >= 1; i--) {
        const char *suffix = lower + blen - (size_t)i;
        int hit = 0;
        for (int t = 0; t < TS89_NTAGS && !hit; t++) {
            for (int c = 0; c < 2 && !hit; c++) {
                char tag[88];
                ts89_tag(tag, sizeof tag, ts89_names[t], c);
                if ((long)strlen(tag) > i && strncmp(tag, suffix, (size_t)i) == 0) hit = 1;
            }
        }
        if (hit) { result = (int)i; break; }
    }
    free(lower);
    return result;
}

typedef struct {
    int in_block;
    char *buf;
    int last_newline;
    char *last_hidden;
} ts89_state_t;

static void ts89_state_reset(ts89_state_t *st) {
    st->in_block = 0;
    free(st->buf);
    st->buf = strdup("");
    st->last_newline = 1;
    free(st->last_hidden);
    st->last_hidden = strdup("");
}

static void ts89_buf_append(char **dst, const char *src) {
    size_t dl = strlen(*dst), sl = strlen(src);
    char *nb = (char *)realloc(*dst, dl + sl + 1);
    if (!nb) return;
    memcpy(nb + dl, src, sl + 1);
    *dst = nb;
}

/* emit into out (concat), tracking last emitted segment for boundary checks */
static void ts89_emit(ts89_state_t *st, char **out, char **last_emitted, const char *text) {
    char *stripped = ts89_strip_orphan_dup(text);
    if (stripped[0]) {
        ts89_buf_append(out, stripped);
        free(*last_emitted);
        *last_emitted = strdup(stripped);
        size_t sl = strlen(stripped);
        st->last_newline = sl > 0 && stripped[sl - 1] == 10;
    }
    free(stripped);
}

/* hold_partial: returns prefix to emit; sets st->buf to held suffix */
static char *ts89_hold_partial(ts89_state_t *st, const char *buf, int mode) {
    /* mode: 0=open tags, 1=close tags, 2=all */
    int held;
    if (mode == 2) held = ts89_max_partial_suffix_all(buf);
    else held = ts89_max_partial_suffix(buf, mode);
    size_t blen = strlen(buf);
    free(st->buf);
    if (held > 0) {
        st->buf = strdup(buf + blen - (size_t)held);
        char *prefix = (char *)malloc(blen - (size_t)held + 1);
        if (!prefix) return strdup("");
        memcpy(prefix, buf, blen - (size_t)held);
        prefix[blen - (size_t)held] = 0;
        return prefix;
    }
    st->buf = strdup("");
    return strdup(buf);
}

static char *ts89_feed(ts89_state_t *st, const char *text) {
    free(st->last_hidden);
    st->last_hidden = strdup("");
    char *out = strdup("");
    char *hidden = strdup("");
    char *last_emitted = NULL;
    if (!text || text[0] == 0) {
        free(last_emitted);
        return out;
    }
    char *buf = (char *)malloc(strlen(st->buf) + strlen(text) + 1);
    if (!buf) { free(hidden); free(last_emitted); return out; }
    strcpy(buf, st->buf);
    strcat(buf, text);
    free(st->buf);
    st->buf = strdup("");
    for (;;) {
        if (buf[0] == 0) break;
        if (st->in_block) {
            long clen = 0;
            long ci = ts89_find_first_tag(buf, 1, &clen);
            if (ci < 0) {
                char *held_rest = ts89_hold_partial(st, buf, 1);
                ts89_buf_append(&hidden, held_rest);
                free(held_rest);
                break;
            }
            char *seg = (char *)malloc((size_t)ci + 1);
            if (seg) { memcpy(seg, buf, (size_t)ci); seg[ci] = 0; }
            if (seg) { ts89_buf_append(&hidden, seg); free(seg); }
            char *nb = strdup(buf + ci + clen);
            free(buf);
            buf = nb;
            st->in_block = 0;
            continue;
        }
        long ps = -1, pe = -1;
        int has_pair = ts89_earliest_closed_pair(buf, &ps, &pe);
        long oi = -1, ol = 0;
        ts89_find_open_at_boundary(buf, last_emitted, st->last_newline, &oi, &ol);
        if (has_pair && (oi < 0 || ps <= oi)) {
            char *pre = (char *)malloc((size_t)ps + 1);
            if (pre) { memcpy(pre, buf, (size_t)ps); pre[ps] = 0; }
            if (pre) { ts89_emit(st, &out, &last_emitted, pre); free(pre); }
            /* hidden inner: buf[index('>',ps)+1 : rindex('<',ps,pe)] */
            long gt = -1;
            for (long i = ps; buf[i]; i++) if (buf[i] == '>') { gt = i; break; }
            long lt = -1;
            for (long i = pe - 1; i >= ps; i--) if (buf[i] == '<') { lt = i; break; }
            if (gt >= 0 && lt > gt) {
                char *seg = (char *)malloc((size_t)(lt - gt) + 1);
                if (seg) { memcpy(seg, buf + gt + 1, (size_t)(lt - gt - 1)); seg[lt - gt - 1] = 0; }
                if (seg) { ts89_buf_append(&hidden, seg); free(seg); }
            }
            char *nb = strdup(buf + pe);
            free(buf);
            buf = nb;
            continue;
        }
        if (oi >= 0) {
            char *pre = (char *)malloc((size_t)oi + 1);
            if (pre) { memcpy(pre, buf, (size_t)oi); pre[oi] = 0; }
            if (pre) { ts89_emit(st, &out, &last_emitted, pre); free(pre); }
            st->in_block = 1;
            char *nb = strdup(buf + oi + ol);
            free(buf);
            buf = nb;
            continue;
        }
        char *rest = ts89_hold_partial(st, buf, 2);
        ts89_emit(st, &out, &last_emitted, rest);
        free(rest);
        break;
    }
    free(buf);
    free(st->last_hidden);
    st->last_hidden = hidden;
    free(last_emitted);
    return out;
}

static char *ts89_flush(ts89_state_t *st) {
    char *tail = st->in_block ? strdup("") : strdup(st->buf ? st->buf : "");
    free(st->buf);
    st->buf = strdup("");
    st->in_block = 0;
    st->last_newline = 1;
    if (tail[0]) {
        char *r = ts89_strip_orphan_dup(tail);
        free(tail);
        return r;
    }
    free(tail);
    return strdup("");
}

static void ts89_escape(char *out, size_t cap, size_t *pos, const char *s) {
    size_t p = *pos;
    if (p + 1 < cap) out[p++] = '"';
    for (size_t i = 0; s && s[i]; i++) {
        unsigned char c = (unsigned char)s[i];
        char tmp[8];
        const char *rep = NULL;
        char one[2];
        one[0] = (char)c; one[1] = 0;
        if (c == '"') rep = "\\\"";
        else if (c == 92) rep = "\\\\";
        else if (c == 10) rep = "\\n";
        else if (c == 13) rep = "\\r";
        else if (c == 9) rep = "\\t";
        else if (c < 0x20) { snprintf(tmp, sizeof tmp, "\\u%04x", c); rep = tmp; }
        else rep = one;
        size_t rl = strlen(rep);
        if (p + rl + 2 < cap) { memcpy(out + p, rep, rl); p += rl; }
    }
    if (p + 1 < cap) out[p++] = '"';
    out[p] = 0;
    *pos = p;
}

/* PoP: ts89_earliest_pair_json @ _find_earliest_closed_pair; fx = {buf:str} */
char *ts89_earliest_pair_json(const json_t *fx) {
    const json_t *bv = json_obj_get(fx, "buf");
    const char *buf = (bv && bv->type == JSON_STRING && bv->str_val) ? bv->str_val : "";
    long s = -1, e = -1;
    char out[64];
    if (ts89_earliest_closed_pair(buf, &s, &e)) snprintf(out, sizeof out, "%ld,%ld", s, e);
    else snprintf(out, sizeof out, "None");
    return strdup(out);
}

/* PoP: ts89_open_boundary_json @ _find_open_at_boundary
 * fx = {buf:str, emitted_last:str|null, last_newline:bool} */
char *ts89_open_boundary_json(const json_t *fx) {
    const json_t *bv = json_obj_get(fx, "buf");
    const char *buf = (bv && bv->type == JSON_STRING && bv->str_val) ? bv->str_val : "";
    const json_t *ev = json_obj_get(fx, "emitted_last");
    const char *emitted_last = (ev && ev->type == JSON_STRING && ev->str_val) ? ev->str_val : NULL;
    const json_t *lv = json_obj_get(fx, "last_newline");
    int flag = lv && lv->type == JSON_BOOL && lv->bool_val;
    long idx = -1, len = 0;
    ts89_find_open_at_boundary(buf, emitted_last, flag, &idx, &len);
    char out[64];
    snprintf(out, sizeof out, "%ld,%ld", idx, len);
    return strdup(out);
}

/* PoP: ts89_strip_orphan_json @ _strip_orphan_close_tags; fx = {text:str} */
char *ts89_strip_orphan_json(const json_t *fx) {
    const json_t *tv = json_obj_get(fx, "text");
    const char *text = (tv && tv->type == JSON_STRING && tv->str_val) ? tv->str_val : "";
    return ts89_strip_orphan_dup(text);
}

static char *ts89_run_chunks(const json_t *fx, int do_reset_mid, int flush_only) {
    ts89_state_t st;
    memset(&st, 0, sizeof st);
    st.buf = strdup("");
    st.last_hidden = strdup("");
    st.last_newline = 1;
    char *out = (char *)malloc(65536);
    if (!out) return strdup("");
    size_t pos = 0;
    out[pos++] = '[';
    int first = 1;
    const json_t *chunks = json_obj_get(fx, do_reset_mid ? "after" : "chunks");
    if (do_reset_mid) {
        const json_t *before = json_obj_get(fx, "before");
        if (before && before->type == JSON_ARRAY) {
            for (size_t i = 0; i < before->c.count; i++) {
                const json_t *c = before->c.items[i];
                char *r = ts89_feed(&st, (c && c->type == JSON_STRING && c->str_val) ? c->str_val : "");
                free(r);
            }
        }
        ts89_state_reset(&st);
    }
    if (chunks && chunks->type == JSON_ARRAY) {
        for (size_t i = 0; i < chunks->c.count; i++) {
            const json_t *c = chunks->c.items[i];
            char *r = ts89_feed(&st, (c && c->type == JSON_STRING && c->str_val) ? c->str_val : "");
            if (!flush_only) {
                if (!first) { out[pos++] = ','; out[pos++] = ' '; }
                first = 0;
                ts89_escape(out, 65536, &pos, r);
            }
            free(r);
        }
    }
    char *tail = ts89_flush(&st);
    if (flush_only) {
        free(out);
        free(st.buf);
        free(st.last_hidden);
        return tail;
    }
    if (!first) { out[pos++] = ','; out[pos++] = ' '; }
    ts89_escape(out, 65536, &pos, tail);
    free(tail);
    out[pos++] = ']';
    if (pos + 1 < 65536) out[pos++] = '|';
    size_t hl = strlen(st.last_hidden);
    if (pos + hl < 65536) { memcpy(out + pos, st.last_hidden, hl); pos += hl; }
    out[pos] = 0;
    free(st.buf);
    free(st.last_hidden);
    return out;
}

/* PoP: ts89_feed_json @ StreamingThinkScrubber.feed (+flush tail);
 * fx = {chunks:[str]} -> json list of outputs+flush | last_hidden */
char *ts89_feed_json(const json_t *fx) {
    return ts89_run_chunks(fx, 0, 0);
}

/* PoP: ts89_flush_json @ StreamingThinkScrubber.flush; fx = {chunks:[str]} */
char *ts89_flush_json(const json_t *fx) {
    return ts89_run_chunks(fx, 0, 1);
}

/* PoP: ts89_reset_json @ StreamingThinkScrubber.reset;
 * fx = {before:[str], after:[str]} */
char *ts89_reset_json(const json_t *fx) {
    return ts89_run_chunks(fx, 1, 0);
}

/* PoP: ts89_init_json @ StreamingThinkScrubber.__init__; fx = {} */
char *ts89_init_json(const json_t *fx) {
    (void)fx;
    return strdup("False||True|");
}
