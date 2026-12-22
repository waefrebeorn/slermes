/*
 * textwrap.h — C text wrapping library (J11: Python textwrap port).
 *
 * Provides text wrapping, filling, and dedent for CLI output.
 * Thread-safe — no global state.
 */

#ifndef SLERMES_TEXTWRAP_H
#define SLERMES_TEXTWRAP_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Max line length for wrapping */
#define TEXTWRAP_MAX_LINE 4096

/** Max wrapped lines */
#define TEXTWRAP_MAX_LINES 1024

/** Wrapped result: array of lines */
typedef struct {
    char  *lines[TEXTWRAP_MAX_LINES];
    int    count;
} textwrap_result_t;

/**
 * Wrap text to fit within `width` columns.
 * Breaks on word boundaries. Tabs expanded, runs of spaces collapsed.
 * Returns result struct with individual lines. Caller free()s each line.
 */
textwrap_result_t textwrap_wrap(const char *text, int width);

/**
 * Fill text: wrap + join with newlines. Caller free()s result.
 */
char *textwrap_fill(const char *text, int width);

/**
 * Dedent: remove common leading whitespace from all lines.
 * Caller free()s result.
 */
char *textwrap_dedent(const char *text);

/**
 * Shorten text to fit within max_len, appending "..." if truncated.
 * Caller free()s result.
 *
 * NOTE: superseded by textwrap_shorten_py(), a faithful port of Python
 * textwrap.shorten (placeholder " [...]", whole words dropped from the
 * end). Kept for legacy callers; no src/ callers exist (2026-08 audit).
 */
char *textwrap_shorten(const char *text, int max_len);

/**
 * PoP: textwrap.shorten(text, width=max_len) — default placeholder
 * " [...]", words dropped from the end until the text plus placeholder
 * fit within max_len. Returns malloc'd string, caller free().
 */
char *textwrap_shorten_py(const char *text, int max_len);

/**
 * PoP: textwrap.indent(text, prefix) — prepend prefix to every line of
 * text except lines consisting solely of whitespace (Python default
 * predicate). Returns malloc'd string, caller free(). NULL prefix is
 * treated as "".
 */
char *textwrap_indent(const char *text, const char *prefix);

/**
 * Split text into chunks at newline boundaries within max_len per chunk.
 * Port of Python feishu_comment._chunk_text().
 * Returns a malloc'd null-terminated string array. Sets *count to the
 * number of chunks. Caller must free each string and the array.
 */
char **textwrap_chunk(const char *text, int max_len, size_t *count);

#ifdef __cplusplus
}
#endif

#endif /* SLERMES_TEXTWRAP_H */
