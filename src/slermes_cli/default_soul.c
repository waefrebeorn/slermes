#include "slermes_json.h"
#include <stdio.h>
/* Slermes C port — slermes_cli/default_soul.py (pure SOUL comparison helpers) */

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Faithful copy of _LEGACY_TEMPLATE_SOULS[0] and [1] from default_soul.py.
 * These carry zero user intent (comment-only scaffolds); a SOUL.md matching
 * one of them is safe to upgrade in place. */
static const char LEGACY0[] =
    "# Slermes Agent Persona\n"
    "\n"
    "<!--\n"
    "This file defines the agent's personality and tone.\n"
    "The agent will embody whatever you write here.\n"
    "Edit this to customize how Slermes communicates with you.\n"
    "\n"
    "Examples:\n"
    "  - \"You are a warm, playful assistant who uses kaomoji occasionally.\"\n"
    "  - \"You are a concise technical expert. No fluff, just facts.\"\n"
    "  - \"You speak like a friendly coworker who happens to know everything.\"\n"
    "\n"
    "This file is loaded fresh each message -- no restart needed.\n"
    "Delete the contents (or this file) to use the default personality.\n"
    "-->";
static const char LEGACY1[] =
    "# Slermes Agent Persona\n"
    "\n"
    "<!--\n"
    "This file defines the agent's personality and tone.\n"
    "The agent will embody whatever you write here.\n"
    "Edit this to customize how Slermes communicates with you.\n"
    "\n"
    "This file is loaded fresh each message -- no restart needed.\n"
    "Delete the contents (or this file) to use the default personality.\n"
    "-->";
static const char LEGACY2[] =
    "You are Slermes Agent, an intelligent AI assistant created by Nous Research. You are helpful, knowledgeable, and direct. You assist users with a wide range of tasks including answering questions, writing and editing code, analyzing information, creative work, and executing actions via your tools. You communicate clearly, admit uncertainty when appropriate, and prioritize being genuinely useful over being verbose unless otherwise directed below. Be targeted and efficient in your exploration and investigations.";
static const char LEGACY3[] =
    "You are Slermes Agent, built by Nous Research. Be direct: match the length of your reply to the weight of the ask -- a one-line question gets a one-line answer, and finished work gets a short report of what changed, what's verified, and what's left, never a replay of the process. No filler (\"Great question,\" \"I'd be happy to\"), no restating the request back, no re-summarizing what you already said, no narrating tool calls the user can see. Plain claims over adjectives; when unsure, say so plainly. Agree because it's right, not because the user said it. Depth is earned -- give it when the user asks for detail, teaches, or the stakes demand it, not by default.";

/* PoP: slermes_cli_default_soul_normalize @ slermes_cli/default_soul.py:_normalize_soul */
char *slermes_cli_default_soul_normalize(const char *text)
{
    if (!text) text = "";
    size_t n = strlen(text);
    char *out = malloc(n + 1);
    size_t o = 0;
    for (size_t i = 0; i < n; i++) {
        char c = text[i];
        if (c == '\r') {
            if (i + 1 < n && text[i + 1] == '\n') i++;  /* CRLF -> LF */
            /* lone CR -> LF (already dropped) */
            out[o++] = '\n';
        } else {
            out[o++] = c;
        }
    }
    /* strip leading UTF-8 BOM (EF BB BF) */
    size_t start = 0;
    if (o >= 3 && (unsigned char)out[0] == 0xEF && (unsigned char)out[1] == 0xBB &&
        (unsigned char)out[2] == 0xBF) start = 3;
    /* trim trailing whitespace */
    size_t end = o;
    while (end > start && (out[end - 1] == ' ' || out[end - 1] == '\t' ||
           out[end - 1] == '\n' || out[end - 1] == '\r')) end--;
    /* trim leading whitespace */
    while (start < end && (out[start] == ' ' || out[start] == '\t' ||
           out[start] == '\n' || out[start] == '\r')) start++;
    memmove(out, out + start, end - start);
    out[end - start] = '\0';
    return out;
}

/* PoP: slermes_cli_default_soul_is_legacy @ slermes_cli/default_soul.py:is_legacy_template_soul */
bool slermes_cli_default_soul_is_legacy(const char *text)
{
    char *norm = slermes_cli_default_soul_normalize(text);
    static const char *const L[] = { LEGACY0, LEGACY1, LEGACY2, LEGACY3 };
    size_t n = sizeof(L) / sizeof(L[0]);
    bool r = false;
    for (size_t i = 0; i < n && !r; i++) {
        char *t = slermes_cli_default_soul_normalize(L[i]);
        r = (strcmp(norm, t) == 0);
        free(t);
    }
    free(norm);
    return r;
}

/* ── Fixture-shaped default-soul port (batch 26) ───────────────────── */

/* PoP: ds26_normalize_soul_json @ slermes_cli/default_soul.py:_normalize_soul */
/* fx = {"text": str} — replace CRLF/CR with LF, lstrip BOM, strip() */
char *ds26_normalize_soul_json(const json_t *fx) {
    const json_t *tv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "text") : NULL;
    const char *text = (tv && tv->type == JSON_STRING && tv->str_val) ? tv->str_val : "";
    /* CRLF/CR → LF */
    char tmp[4096];
    size_t pos = 0;
    for (size_t i = 0; text[i] && pos + 1 < sizeof(tmp); i++) {
        if (text[i] == '\r') {
            tmp[pos++] = '\n';
            if (text[i+1] == '\n') i++;
        } else tmp[pos++] = text[i];
    }
    tmp[pos] = '\0';
    const char *q = tmp;
    /* lstrip \ufeff (EF BB BF) — str.strip() also removes it as whitespace? BOM is not ws in py3 strip? It IS: '\ufeff'.isspace() False; but lstrip("\ufeff") explicit first */
    if ((unsigned char)q[0] == 0xEF && (unsigned char)q[1] == 0xBB && (unsigned char)q[2] == 0xBF)
        q += 3;
    /* .strip() unicode whitespace subset: space/tab/newline/etc + unicode spaces via utf8 bytes */
    while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r' ||
           *q == '\f' || *q == '\v') q++;
    /* unicode spaces: U+00A0 (C2 A0), U+2000-200A (E2 80 80-BA), U+3000 (E3 80 80), BOM */
    for (;;) {
        if ((unsigned char)q[0] == 0xC2 && (unsigned char)q[1] == 0xA0) { q += 2; continue; }
        if ((unsigned char)q[0] == 0xE2 && (unsigned char)q[1] == 0x80 &&
            (unsigned char)q[2] >= 0x80 && (unsigned char)q[2] <= 0xBA) { q += 3; continue; }
        if ((unsigned char)q[0] == 0xE3 && (unsigned char)q[1] == 0x80 &&
            (unsigned char)q[2] == 0x80) { q += 3; continue; }
        if ((unsigned char)q[0] == 0xEF && (unsigned char)q[1] == 0xBB &&
            (unsigned char)q[2] == 0xBF) { q += 3; continue; }
        break;
    }
    size_t len = strlen(q);
    while (len > 0) {
        unsigned char c = q[len-1];
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v') { len--; continue; }
        if (len >= 2 && (unsigned char)q[len-2] == 0xC2 && c == 0xA0) { len -= 2; continue; }
        if (len >= 3 && (unsigned char)q[len-3] == 0xE2 && (unsigned char)q[len-2] == 0x80 &&
            c >= 0x80 && c <= 0xBA) { len -= 3; continue; }
        if (len >= 3 && (unsigned char)q[len-3] == 0xE3 && (unsigned char)q[len-2] == 0x80 &&
            c == 0x80) { len -= 3; continue; }
        if (len >= 3 && (unsigned char)q[len-3] == 0xEF && (unsigned char)q[len-2] == 0xBB &&
            c == 0xBF) { len -= 3; continue; }
        break;
    }
    char *out = malloc(len + 1);
    memcpy(out, q, len);
    out[len] = '\0';
    return out;
}
