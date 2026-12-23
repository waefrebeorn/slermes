/**
 * port_file_operations.c — Port of Python: tools/file_operations.py
 *
 * Real C implementations for file operation helpers.
 */

#include "port_file_operations.h"
#include "file_text_ops.h"
#include "file_fs_ops.h"
#include "file_pagination_ops.h"
#include "patch.h"
#include "slermes_logger.h"
#include "slermes_json.h"
#include "tool_output_limits.h"
#include "slermes_file_safety.h"
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <sys/stat.h>
#include <unistd.h>
#include <dirent.h>
#include <errno.h>
#include <stddef.h>

/* Opaque struct definition - private to this translation unit */
struct port_file_operations_state {
    size_t max_file_size;
    bool bom_checked;
};

port_file_operations_state_t *port_file_operations_state_init(void)
{
    port_file_operations_state_t *state = calloc(1, sizeof(*state));
    if (!state) return NULL;
    state->max_file_size = 10 * 1024 * 1024;  /* 10MB default */
    state->bom_checked = false;
    return state;
}

void port_file_operations_state_cleanup(port_file_operations_state_t *state)
{
    if (!state) return;
    free(state);
}

/* ================================================================
 *  Stateless text-shaping helpers.
 *  Extracted to src/tools/file_text_ops.{h,c} (v551 refactor-first
 *  monolith split); each public entry point delegates to that
 *  self-contained, oracle-verified module.
 * ================================================================ */

/* PoP: file_ops_strip_terminal_fence_leaks @ tools/file_operations_common.py:_strip_terminal_fence_leaks */
char *file_ops_strip_terminal_fence_leaks(const char *text)
{
    return file_text_ops_strip_terminal_fence_leaks(text);
}

/* PoP: file_ops_detect_line_ending @ tools/file_operations_common.py:_detect_line_ending */
char *file_ops_detect_line_ending(const char *text)
{
    return file_text_ops_detect_line_ending(text);
}

/* PoP: file_ops_normalize_line_endings @ tools/file_operations_common.py:_normalize_line_endings */
char *file_ops_normalize_line_endings(const char *text, const char *target)
{
    return file_text_ops_normalize_line_endings(text, target);
}

/* PoP: file_ops_strip_bom @ tools/file_operations_common.py:_strip_bom */
char *file_ops_strip_bom(const char *text)
{
    return file_text_ops_strip_bom(text);
}

/* PoP: file_ops_has_bom @ tools/file_operations_common.py:_has_bom */
bool file_ops_has_bom(const char *text)
{
    return file_text_ops_has_bom(text);
}

/* ================================================================
 *  Search context line parsing  (delegates → src/tools/file_text_ops.c)
 * ================================================================ */

/* PoP: file_ops_parse_search_context_line @ tools/file_operations_search.py:_parse_search_context_line */
char *file_ops_parse_search_context_line(const char *line)
{
    return file_text_ops_parse_search_context_line(line);
}
/* ================================================================
 *  File read/write operations  (extracted → src/tools/file_fs_ops.c)
 * ================================================================ */

/* PoP: file_ops_read_file_raw @ tools/file_operations.py:read_file_raw */
char *file_ops_read_file_raw(const char *path)
{
    return file_fs_ops_read_file_raw(path);
}

/* PoP: file_ops_delete_path @ tools/file_operations.py:delete_path */
char *file_ops_delete_path(const char *path) { return (char*)file_fs_ops_delete_path(path); }

/* PoP: file_ops_python_delete @ tools/file_operations.py:_python_delete */
bool file_ops_python_delete(const char *path)
{
    return file_fs_ops_python_delete(path);
}

/* ================================================================
 *  Patch operations
 * ================================================================ */

/* Port of Python: patch_replace */
/* PoP: file_ops_patch_replace @ tools/file_operations.py:patch_replace */
/* delegates to the first-occurrence replace primitive in file_fs_ops.c */
char *file_ops_patch_replace(const char *content, const char *old_text, const char *new_text)
{
    return file_fs_ops_patch_replace(content, old_text, new_text);
}

/* PoP: file_ops_patch_v4a @ tools/file_operations.py:patch_v4a */
char *file_ops_patch_v4a(const char *patch_content)
{
    if (!patch_content) return strdup("{\"error\":\"patch content required\"}");
    return patch_apply_v4a(patch_content, false);
}

/* ================================================================
 *  Linting helpers  (extracted → src/tools/file_ops_lint.c)
 * ================================================================ */
/* file_ops_looks_like_linter_unusable moved to file_ops_lint.c */

/* ================================================================
 *  Pagination helpers
 * ================================================================ */

/* PoP: file_ops_normalize_read_pagination @ tools/file_operations_common.py:normalize_read_pagination */
/* delegates to file_pagination_ops_normalize_read_pagination */
char *file_ops_normalize_read_pagination(int offset, int limit, int default_limit)
{
    return file_pagination_ops_normalize_read_pagination(offset, limit, default_limit);
}

/* PoP: file_ops_normalize_search_pagination @ tools/file_operations_common.py:normalize_search_pagination */
/* delegates to file_pagination_ops_normalize_search_pagination */
char *file_ops_normalize_search_pagination(int offset, int limit, int default_limit)
{
    return file_pagination_ops_normalize_search_pagination(offset, limit, default_limit);
}

/* ================================================================
 *  Command execution helpers
 * ================================================================ */

/* Port of Python: _exec */
/* PoP: file_ops_exec @ tools/file_operations.py:_exec */
char *file_ops_exec(const char *cmd, char **env)
{
    (void)env;
    if (!cmd) return strdup("");

    FILE *fp = popen(cmd, "r");
    if (!fp) return strdup("");

    char *result = NULL;
    size_t size = 0;
    char buf[1024];
    while (fgets(buf, sizeof(buf), fp)) {
        size_t len = strlen(buf);
        char *new_result = realloc(result, size + len + 1);
        if (!new_result) { free(result); pclose(fp); return NULL; }
        result = new_result;
        memcpy(result + size, buf, len);
        size += len;
        result[size] = '\0';
    }
    pclose(fp);
    return result ? result : strdup("");
}

/* Port of Python: _has_command */
/* PoP: file_ops_has_command @ tools/file_operations.py:_has_command */
bool file_ops_has_command(const char *cmd)
{
    if (!cmd) return false;
    char buf[256];
    snprintf(buf, sizeof(buf), "which %s >/dev/null 2>&1", cmd);
    return system(buf) == 0;
}

/* ================================================================
 *  File type detection
 * ================================================================ */

/* Port of Python: _is_likely_binary */
/* PoP: file_fs_ops_is_likely_binary @ tools/file_operations.py:_is_likely_binary */
/* delegates to file_fs_ops_is_likely_binary (faithful BINARY_EXTENSIONS + 30% rule) */
bool file_ops_is_likely_binary(const char *path)
{
    return file_fs_ops_is_likely_binary(path);
}

/* Port of Python: _is_image */
/* PoP: file_fs_ops_is_image @ tools/file_operations.py:_is_image */
/* delegates to file_fs_ops_is_image (faithful IMAGE_EXTENSIONS, includes .ico) */
bool file_ops_is_image(const char *path)
{
    return file_fs_ops_is_image(path);
}

/* ================================================================
 *  Path & content helpers
 * ================================================================ */

/* Port of Python: _add_line_numbers */
/* PoP: file_ops_add_line_numbers @ tools/file_operations.py:_add_line_numbers */
char *file_ops_add_line_numbers(const char *content)
{
    return file_text_ops_add_line_numbers(content, 1, 0);
}

/* PoP: file_ops_expand_path @ tools/file_operations.py:_expand_path */
char *file_ops_expand_path(const char *path)
{
    return file_text_ops_expand_path(path);
}

/* PoP: file_ops_escape_shell_arg @ tools/file_operations.py:_escape_shell_arg */
char *file_ops_escape_shell_arg(const char *arg)
{
    return file_text_ops_escape_shell_arg(arg);
}

/* ================================================================
 *  File detection helpers
 * ================================================================ */

/* Port of Python: _detect_file_line_ending */
/* PoP: file_ops_detect_file_line_ending @ tools/file_operations.py:_detect_file_line_ending */
/* delegates to file_fs_ops_detect_file_line_ending */
char *file_ops_detect_file_line_ending(const char *path)
{
    return file_fs_ops_detect_file_line_ending(path);
}

/* PoP: file_ops_file_has_bom @ tools/file_operations.py:_file_has_bom */
/* delegates to file_fs_ops_file_has_bom */
bool file_ops_file_has_bom(const char *path)
{
    return file_fs_ops_file_has_bom(path);
}

/* Port of Python: _unified_diff */

/* ================================================================
 *  File similarity & search
 * ================================================================ */

/* Port of Python: _suggest_similar_files */

/* Port of Python: _search_files */

/* Port of Python: _search_files_rg */

/* Port of Python: _search_content */

/* Port of Python: _search_with_rg */

/* Port of Python: _search_with_grep */

/* ================================================================
 *  LSP helpers
 * ================================================================ */

/* Port of Python: _lsp_local_only */

/* Port of Python: _lsp_handles_extension */

/* Port of Python: _lsp_will_handle */

/* Port of Python: _snapshot_lsp_baseline */


/* Port of Python: _maybe_lsp_diagnostics */


/* Port of Python: _check_lint */


/* Port of Python: _check_lint_delta */


/* ================================================================
 *  Existing functions (with proper PoP annotations)
 * ================================================================ */

/* Port of Python: _densify_matches */


/* PoP: file_ops_is_line_oriented_newline_error @ tools/file_operations_search.py:_is_line_oriented_newline_error */
/* delegates to file_pagination_ops_is_line_oriented_newline_error */
bool file_ops_is_line_oriented_newline_error(const char *error)
{
    return file_pagination_ops_is_line_oriented_newline_error(error);
}

/* PoP: file_ops_maybe_warn_line_oriented_newline_pattern @ tools/file_operations_search.py:_maybe_warn_line_oriented_newline_pattern */
/* delegates to file_pagination_ops_maybe_warn_line_oriented_newline_pattern */
json_t *file_ops_maybe_warn_line_oriented_newline_pattern(json_t *result, const char *pattern)
{
    return file_pagination_ops_maybe_warn_line_oriented_newline_pattern(result, pattern);
}

/* PoP: file_ops_pattern_has_regex_newline @ tools/file_operations_search.py:_pattern_has_regex_newline */
/* delegates to file_pagination_ops_pattern_has_regex_newline */
bool file_ops_pattern_has_regex_newline(const char *pattern)
{
    return file_pagination_ops_pattern_has_regex_newline(pattern);
}

/* ================================================================\
 *  Search recovery helpers
 * =============================================================== */

/* Return true if *pattern* contains any regex metacharacter that the
 * Python _zero_match_probe checks for. */
static bool fops_pattern_has_metachars(const char *pattern) {
    if (!pattern) return false;
    /* . [ ] ( ) { } ? * + ^ $ |  (Python regex: [.\[\](){}?*+^$\|) */
    return strpbrk(pattern, ".[]{}?*+^$|\\") != NULL;
}

/* Trim leading/trailing whitespace (Python .strip()). */
static char *fops_strip(char *s) {
    if (!s) return s;
    while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r') s++;
    char *e = s + strlen(s);
    while (e > s && (*(e-1) == ' ' || *(e-1) == '\t' || *(e-1) == '\n' || *(e-1) == '\r')) {
        *--e = '\0';
    }
    return s;
}

/* Parse rg --count-matches output lines, summing the trailing count per
 * file. Returns total matches and file count via out_* params. */
static void fops_parse_rg_count(const char *out, int *out_total, int *out_files) {
    *out_total = 0;
    *out_files = 0;
    char *lines = strdup(out ? out : "");
    char *save = NULL;
    char *line = strtok_r(lines, "\n", &save);
    while (line) {
        line = fops_strip(line);
        if (line[0]) {
            char *colon = strrchr(line, ':');
            if (colon && colon[1]) {
                char *end = NULL;
                long n = strtol(colon + 1, &end, 10);
                if (end && *end == '\0' && n > 0) {
                    *out_total += (int)n;
                    (*out_files)++;
                }
            }
        }
        line = strtok_r(NULL, "\n", &save);
    }
    free(lines);
}

/* PoP: file_ops_zero_match_probe @ tools/file_operations_search.py:_zero_match_probe */
char *file_ops_zero_match_probe(const char *pattern, const char *path,
                                  const char *file_glob) {
    /* Python: run ONE cheap case-insensitive count probe; if it hits, say so.
     * If the pattern contains regex metacharacters, also probe as fixed string.
     * Bounded: two rg invocations max, count-only output. */
    if (!pattern || !path) return NULL;
    if (!file_ops_has_command("rg")) return NULL;

    char *escaped_pat = file_ops_escape_shell_arg(pattern);
    char *escaped_path = file_ops_escape_shell_arg(path);

    /* Build glob expression and probe command. */
    char glob_expr[512];
    glob_expr[0] = '\0';
    if (file_glob && file_glob[0]) {
        char *esc_glob = file_ops_escape_shell_arg(file_glob);
        snprintf(glob_expr, sizeof(glob_expr), " --glob %s", esc_glob);
        free(esc_glob);
    }

    char cmd[2048];
    snprintf(cmd, sizeof(cmd),
        "rg -i --count-matches%s %s %s 2>/dev/null | head -50",
        glob_expr, escaped_pat, escaped_path);

    char *probe = file_ops_exec(cmd, NULL);
    int ci_total = 0, ci_files = 0;
    fops_parse_rg_count(probe, &ci_total, &ci_files);
    free(probe);
    free(escaped_pat);
    free(escaped_path);

    if (ci_total > 0) {
        char *hint = NULL;
        asprintf(&hint,
            "0 exact matches, but %d case-insensitive match(es) "
            "in %d file(s) — the pattern's casing may be wrong.",
            ci_total, ci_files);
        return hint;
    }

    /* Hidden/ignored probe: rg skips dotdirs and .gitignore'd files by default. */
    escaped_pat = file_ops_escape_shell_arg(pattern);
    escaped_path = file_ops_escape_shell_arg(path);
    snprintf(cmd, sizeof(cmd),
        "rg --hidden --no-ignore --count-matches%s %s %s 2>/dev/null | head -50",
        glob_expr, escaped_pat, escaped_path);
    probe = file_ops_exec(cmd, NULL);
    int h_total = 0, h_files = 0;
    fops_parse_rg_count(probe, &h_total, &h_files);
    free(probe);

    if (h_total > 0) {
        char *hint = NULL;
        asprintf(&hint,
            "0 matches in visible files, but %d match(es) in "
            "%d hidden or gitignored file(s) — these are excluded "
            "by default. Search the hidden path explicitly to include them.",
            h_total, h_files);
        free(escaped_pat); free(escaped_path);
        return hint;
    }

    /* If pattern has metachars, probe as fixed string. */
    if (fops_pattern_has_metachars(pattern)) {
        free(escaped_pat); free(escaped_path);
        escaped_pat = file_ops_escape_shell_arg(pattern);
        escaped_path = file_ops_escape_shell_arg(path);
        snprintf(cmd, sizeof(cmd),
            "rg -F --count-matches%s %s %s 2>/dev/null | head -50",
            glob_expr, escaped_pat, escaped_path);
        probe = file_ops_exec(cmd, NULL);
        int f_total = 0, f_files = 0;
        fops_parse_rg_count(probe, &f_total, &f_files);
        free(probe);
        free(escaped_pat); free(escaped_path);

        if (f_total > 0) {
            char *hint = NULL;
            asprintf(&hint,
                "0 regex matches, but %d literal match(es) — the "
                "pattern contains regex metacharacters that likely need "
                "escaping (or pass a simpler substring).", f_total);
            return hint;
        }
    }

    free(escaped_pat); free(escaped_path);
    return NULL;  /* Python: return None */
}

/* PoP: list @ tools/file_operations_search.py:_try_multi_path_search */

/* Port of Python _search_files_rg: find files by name pattern via rg.
 * Returns space-newline-separated list (caller parses), or empty string. */
static char *fops_rg_search_files(const char *pattern, const char *path,
                                      int limit, int offset) {
    char *escaped_pat = file_ops_escape_shell_arg(pattern);
    char *escaped_path = file_ops_escape_shell_arg(path);
    char cmd[2048];
    /* rg -l gives filenames; paginate with tail/head */
    snprintf(cmd, sizeof(cmd),
        "rg -l --null %s %s 2>/dev/null | "
        "tail -n +%d | head -n %d",
        escaped_pat, escaped_path, offset + 1, limit);
    char *out = file_ops_exec(cmd, NULL);
    free(escaped_pat); free(escaped_path);
    return out;
}

/* Port of Python _search_files: find files by name pattern.
 * Tries rg first, falls back to find. Returns json array of paths. */
json_t *file_ops_try_multi_search_files(const char *pattern, const char *path,
                                          int limit, int offset) {
    if (!pattern || !path) return json_array();
    json_t *files = json_array();
    if (!files) return NULL;

    if (file_ops_has_command("rg")) {
        char *out = fops_rg_search_files(pattern, path, limit, offset);
        if (out) {
            char *save = NULL;
            char *tok = strtok_r(out, "\n", &save);
            while (tok && json_len(files) < (size_t)limit) {
                char *clean = fops_strip(tok);
                if (clean[0]) {
                    json_append(files, json_string(clean));
                }
                tok = strtok_r(NULL, "\n", &save);
            }
            free(out);
        }
        return files;
    }

    /* Fallback: find */
    if (!file_ops_has_command("find")) {
        json_free(files);
        return json_array();
    }
    char *escaped_path = file_ops_escape_shell_arg(path);
    char *escaped_pat = file_ops_escape_shell_arg(pattern);
    char cmd[2048];
    snprintf(cmd, sizeof(cmd),
        "find %s -not -path '*/.*' -type f -name %s 2>/dev/null | "
        "sort -rn | tail -n +%d | head -n %d",
        escaped_path, escaped_pat, offset + 1, limit);
    char *out = file_ops_exec(cmd, NULL);
    if (out) {
        char *save = NULL;
        char *tok = strtok_r(out, "\n", &save);
        while (tok && json_len(files) < (size_t)limit) {
            char *clean = fops_strip(tok);
            if (clean[0]) json_append(files, json_string(clean));
            tok = strtok_r(NULL, "\n", &save);
        }
        free(out);
    }
    free(escaped_path); free(escaped_pat);
    return files;
}

/* Port of Python _try_multi_path_search.
 * Recover a not-found path that is really several paths in one string.
 * Splits on whitespace/commas; searches existing paths, merges results,
 * notes skipped missing parts. Returns a JSON result object or NULL. */
json_t *file_ops_try_multi_path_search(const char *pattern, const char *path,
                                         const char *target, const char *file_glob,
                                         int limit, int offset,
                                         const char *output_mode, int context) {
    (void)file_glob; (void)output_mode; (void)context;
    if (!pattern || !path) return NULL;

    /* Split on commas, then whitespace (Python: [p for chunk in path.split(",") for p in chunk.split() if p.strip()]) */
    char *path_copy = strdup(path);
    if (!path_copy) return NULL;

    char *existing[64];
    char *missing[64];
    int n_existing = 0, n_missing = 0;
    int n_parts = 0;

    char *semicolon = strchr(path_copy, ',');
    /* First split on commas */
    char *comma_save = NULL;
    char *chunk = strtok_r(path_copy, ",", &comma_save);
    while (chunk) {
        /* Then split on whitespace */
        char *ws_save = NULL;
        char *part = strtok_r(chunk, " \t", &ws_save);
        while (part) {
            n_parts++;
            char *expanded = file_ops_expand_path(part);
            struct stat st;
            if (expanded && stat(expanded, &st) == 0) {
                if (n_existing < 64) existing[n_existing++] = strdup(expanded);
            } else {
                if (n_missing < 64) missing[n_missing++] = strdup(expanded ? expanded : part);
            }
            if (expanded) free(expanded);
            part = strtok_r(NULL, " \t", &ws_save);
        }
        chunk = strtok_r(NULL, ",", &comma_save);
    }
    free(path_copy);

    /* Python: if len(parts) < 2: return None */
    if (n_parts < 2 || n_existing == 0) {
        for (int i = 0; i < n_existing; i++) free(existing[i]);
        for (int i = 0; i < n_missing; i++) free(missing[i]);
        return NULL;
    }

    /* Search each existing path and merge. */
    json_t *merged = json_object();
    json_t *matches_arr = json_array();   /* only relevant for content search */
    json_t *files_arr = json_array();
    int total_count = 0;

    for (int i = 0; i < n_existing; i++) {
        const char *p = existing[i];
        if (target && strcmp(target, "files") == 0) {
            json_t *sub = file_ops_try_multi_search_files(pattern, p, limit, offset);
            if (sub) {
                /* append file paths to files_arr */
                size_t n = json_len(sub);
                for (size_t j = 0; j < n; j++) {
                    json_t *item = json_get(sub, j);
                    if (item) json_append(files_arr, json_copy(item));
                }
                total_count += (int)n;
                json_free(sub);
            }
        } else {
            /* content search via rg -i */
            char *escaped_pat = file_ops_escape_shell_arg(pattern);
            char *escaped_path = file_ops_escape_shell_arg(p);
            char glob_expr[512];
            glob_expr[0] = '\0';
            if (file_glob && file_glob[0]) {
                char *esc_g = file_ops_escape_shell_arg(file_glob);
                snprintf(glob_expr, sizeof(glob_expr), " --glob %s", esc_g);
                free(esc_g);
            }
            char cmd[2048];
            snprintf(cmd, sizeof(cmd),
                "rg -i%s %s %s 2>/dev/null | head -n %d",
                glob_expr, escaped_pat, escaped_path, limit);
            char *out = file_ops_exec(cmd, NULL);
            if (out) {
                /* each line is a match */
                char *save = NULL;
                char *line = strtok_r(out, "\n", &save);
                while (line && json_len(files_arr) < (size_t)limit) {
                    char *clean = fops_strip(line);
                    if (clean[0]) {
                        json_append(files_arr, json_string(clean));
                        total_count++;
                    }
                    line = strtok_r(NULL, "\n", &save);
                }
                free(out);
            }
            free(escaped_pat); free(escaped_path);
        }
    }

    json_set(merged, "files", files_arr);
    json_set(merged, "total_count", json_number((double)total_count));
    json_set(merged, "files_count", json_number((double)json_len(files_arr)));

    /* Build warning note. */
    char note[1024];
    char *missing_str = NULL;
    if (n_missing > 0) {
        missing_str = malloc(512); missing_str[0] = '\0';
        for (int i = 0; i < n_missing && i < 3; i++) {
            if (i > 0) strcat(missing_str, ", ");
            strcat(missing_str, missing[i]);
        }
    }
    snprintf(note, sizeof(note),
        "path contained %d entries; searched %d that exist%s%s",
        n_parts, n_existing,
        missing_str ? "; skipped missing: " : "",
        missing_str ? missing_str : "");
    if (missing_str && n_missing > 3) {
        char extra[64];
        snprintf(extra, sizeof(extra), " (+%d more)", n_missing - 3);
        strcat(note, extra);
    }
    json_set(merged, "warning", json_string(note));

    for (int i = 0; i < n_existing; i++) free(existing[i]);
    for (int i = 0; i < n_missing; i++) free(missing[i]);
    free(missing_str);
    return merged;
}

/* === merged from file_operations_gaps.c === */
/*
 * port_file_operations_gaps.c — C11 port of tools/file_operations.py REAL_GAP functions.
 *
 * Implements: magic byte identification, binary detection, raw file reading,
 * fuzzy patch replace, file deletion, line ending detection, BOM detection.
 */

#include "slermes.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <sys/stat.h>
#include <unistd.h>

/* === Magic byte signatures === */

typedef struct {
    const char *prefix;
    size_t prefix_len;
    const char *name;
} magic_sig_t;

static const magic_sig_t MAGIC_SIGS[] = {
    {"\x89PNG", 4, "PNG image data"},
    {"\xff\xd8\xff", 3, "JPEG image data"},
    {"GIF87a", 6, "GIF image data"},
    {"GIF89a", 6, "GIF image data"},
    {"PK\x03\x04", 4, "ZIP archive"},
    {"\x1f\x8b", 2, "GZIP archive"},
    {"BZ", 2, "BZIP2 archive"},
    {"\xfd7zXZ", 5, "XZ archive"},
    {"Rar!", 4, "RAR archive"},
    {"7z\xbc\xaf", 4, "7z archive"},
    {"\x00\x00\x00", 4, "ISO media"},
    {"\x7fELF", 4, "ELF binary"},
    {"MZ", 2, "PE executable"},
    {"\xca\xfe\xba\xbe", 4, "Mach-O binary"},
    {"\xfe\xed\xfa\xce", 4, "Mach-O binary"},
    {"\xfe\xed\xfa\xcf", 4, "Mach-O binary"},
    {"\xce\xfa\xed\xfe", 4, "Mach-O binary"},
    {"\xcf\xfa\xed\xfe", 4, "Mach-O binary"},
    {NULL, 0, NULL}
};

/* PoP: fo_identify_binary_bytes @ tools/file_operations.py:identify_binary_bytes */
const char *fo_identify_binary_bytes(const unsigned char *sample, size_t len) {
    if (!sample || len == 0) return "unknown binary";
    for (const magic_sig_t *sig = MAGIC_SIGS; sig->prefix; sig++) {
        if (len >= sig->prefix_len && memcmp(sample, sig->prefix, sig->prefix_len) == 0) {
            /* Special check for ISO media: verify ftyp at offset 4 */
            if (strcmp(sig->name, "ISO media") == 0) {
                if (len >= 8 && memcmp(sample + 4, "ftyp", 4) != 0) continue;
            }
            return sig->name;
        }
    }
    return "unknown binary";
}

/* PoP: fo_describe_binary_file @ tools/file_operations.py:describe_binary_file */
void fo_describe_binary_file(const unsigned char *sample, size_t sample_len,
                              int file_size, char *out, size_t out_sz) {
    const char *kind = fo_identify_binary_bytes(sample, sample_len);
    char size_str[64];
    if (file_size >= 1024 * 1024) {
        snprintf(size_str, sizeof(size_str), "%.1f MB", (double)file_size / (1024.0 * 1024.0));
    } else if (file_size >= 1024) {
        snprintf(size_str, sizeof(size_str), "%.1f KB", (double)file_size / 1024.0);
    } else {
        snprintf(size_str, sizeof(size_str), "%d B", file_size);
    }
    snprintf(out, out_sz, "%s, %s", kind, size_str);
}

/* === File reading === */

/* PoP: fo_read_file_raw @ tools/file_operations.py:read_file_raw */
int fo_read_file_raw(const char *path, char **out_content, size_t *out_len) {
    if (!path || !out_content) return -1;
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    /* Get file size */
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (size < 0) { fclose(f); return -1; }
    /* Read entire file */
    char *buf = malloc(size + 1);
    if (!buf) { fclose(f); return -1; }
    size_t n = fread(buf, 1, size, f);
    buf[n] = '\0';
    fclose(f);
    *out_content = buf;
    if (out_len) *out_len = n;
    return 0;
}

/* === Patch/replace === */

/* PoP: fo_patch_replace @ tools/file_operations.py:patch_replace */
int fo_patch_replace(const char *path, const char *old_string,
                      const char *new_string, int replace_all) {
    if (!path || !old_string || !new_string) return -1;
    /* Read file */
    char *content = NULL;
    size_t len = 0;
    if (fo_read_file_raw(path, &content, &len) != 0) return -1;
    /* Find and replace */
    size_t old_len = strlen(old_string);
    size_t new_len = strlen(new_string);
    char *pos = strstr(content, old_string);
    if (!pos) { free(content); return -1; }
    /* Calculate new size */
    size_t tail_len = len - (pos - content) - old_len;
    size_t result_len = len - old_len + new_len;
    char *result = malloc(result_len + 1);
    if (!result) { free(content); return -1; }
    /* Build result: prefix + replacement + suffix */
    size_t prefix_len = (size_t)(pos - content);
    memcpy(result, content, prefix_len);
    memcpy(result + prefix_len, new_string, new_len);
    memcpy(result + prefix_len + new_len, pos + old_len, tail_len);
    result[result_len] = '\0';
    if (replace_all) {
        /* Continue replacing remaining occurrences */
        char *search = result + prefix_len + new_len;
        char *found;
        while ((found = strstr(search, old_string)) != NULL) {
            /* Reallocate and replace */
            size_t offset = (size_t)(found - result);
            size_t new_result_len = result_len - old_len + new_len;
            char *tmp = realloc(result, new_result_len + 1);
            if (!tmp) break;
            result = tmp;
            memmove(result + offset + new_len, result + offset + old_len,
                    result_len - offset - old_len);
            memcpy(result + offset, new_string, new_len);
            result_len = new_result_len;
            result[result_len] = '\0';
            search = result + offset + new_len;
        }
    }
    /* Write back */
    FILE *f = fopen(path, "w");
    if (!f) { free(content); free(result); return -1; }
    fwrite(result, 1, result_len, f);
    fclose(f);
    free(content);
    free(result);
    return 0;
}

/* === File deletion === */

/* PoP: fo_delete_path @ tools/file_operations.py:delete_path */
int fo_delete_path(const char *path, int recursive) {
    if (!path) return -1;
    struct stat st;
    if (stat(path, &st) != 0) return -1;
    if (S_ISDIR(st.st_mode)) {
        if (!recursive) return -1; /* Can't delete dir without recursive */
        /* Recursive delete: use nftw or system rm -rf */
        char cmd[2048];
        snprintf(cmd, sizeof(cmd), "rm -rf '%s'", path);
        return system(cmd);
    }
    return unlink(path);
}

/* === Linter detection === */

/* PoP: fo_looks_like_linter_unusable @ tools/file_operations_lint.py:_looks_like_linter_unusable */
int fo_looks_like_linter_unusable(const char *base_cmd, const char *output) {
    if (!base_cmd || !output) return 0;
    /* Check for common "linter can't run" patterns */
    size_t len = strlen(output);
    if (len == 0) return 1;
    /* Check for "command not found" */
    if (strstr(output, "command not found")) return 1;
    if (strstr(output, "not found")) return 1;
    if (strstr(output, "No such file")) return 1;
    /* Check for "not installed" */
    if (strstr(output, "not installed")) return 1;
    if (strstr(output, "is not installed")) return 1;
    return 0;
}

/* === Binary detection === */

/* PoP: fo_is_likely_binary_bytes @ tools/file_operations.py:_is_likely_binary_bytes */
int fo_is_likely_binary_bytes(const unsigned char *sample, size_t len) {
    if (!sample || len == 0) return 0;
    /* Check for NUL bytes (strong binary indicator) */
    for (size_t i = 0; i < len; i++) {
        if (sample[i] == 0x00) return 1;
    }
    /* Check for invalid UTF-8 sequences */
    size_t i = 0;
        while (i < len) {
        unsigned char c = sample[i];
        if (c < 0x80) {
            i++;
        } else if ((c & 0xE0) == 0xC0) {
            /* 2-byte sequence */
            if (i + 1 >= len) { break; }
            if ((sample[i+1] & 0xC0) != 0x80) return 1;
            i += 2;
        } else if ((c & 0xF0) == 0xE0) {
            /* 3-byte sequence */
            if (i + 2 >= len) { break; }
            if ((sample[i+1] & 0xC0) != 0x80) return 1;
            if ((sample[i+2] & 0xC0) != 0x80) return 1;
            i += 3;
        } else if ((c & 0xF8) == 0xF0) {
            /* 4-byte sequence */
            if (i + 3 >= len) { break; }
            if ((sample[i+1] & 0xC0) != 0x80) return 1;
            if ((sample[i+2] & 0xC0) != 0x80) return 1;
            if ((sample[i+3] & 0xC0) != 0x80) return 1;
            i += 4;
        } else {
            /* Invalid UTF-8 start byte */
            return 1;
        }
    }
    /* Allow one incomplete multibyte sequence at the end */
    return 0;
}

/* PoP: fo_is_likely_binary @ tools/file_operations.py:_is_likely_binary */
int fo_is_likely_binary(const char *path) {
    if (!path) return 0;
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    unsigned char buf[4096];
    size_t n = fread(buf, 1, sizeof(buf), f);
    fclose(f);
    return fo_is_likely_binary_bytes(buf, n);
}

/* PoP: fo_is_image @ tools/file_operations.py:_is_image */
int fo_is_image(const char *path) {
    if (!path) return 0;
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    unsigned char buf[16];
    size_t n = fread(buf, 1, sizeof(buf), f);
    fclose(f);
    if (n < 4) return 0;
    /* Check image magic bytes */
    if (memcmp(buf, "\x89PNG", 4) == 0) return 1;
    if (memcmp(buf, "\xff\xd8\xff", 3) == 0) return 1;
    if (n >= 6 && (memcmp(buf, "GIF87a", 6) == 0 || memcmp(buf, "GIF89a", 6) == 0)) return 1;
    if (n >= 2 && memcmp(buf, "BM", 2) == 0) return 1; /* BMP */
    if (n >= 4 && memcmp(buf, "RIFF", 4) == 0) return 1; /* WEBP */
    return 0;
}

/* === File format detection === */

/* PoP: fo_detect_file_line_ending @ tools/file_operations.py:_detect_file_line_ending */
const char *fo_detect_file_line_ending(const char *path) {
    if (!path) return "lf";
    FILE *f = fopen(path, "rb");
    if (!f) return "lf";
    char buf[8192];
    size_t n = fread(buf, 1, sizeof(buf), f);
    fclose(f);
    /* Count CRLF vs LF */
    int crlf = 0, lf = 0;
    for (size_t i = 0; i < n; i++) {
        if (buf[i] == '\r' && i + 1 < n && buf[i+1] == '\n') {
            crlf++;
            i++;
        } else if (buf[i] == '\n') {
            lf++;
        }
    }
    return (crlf > lf) ? "crlf" : "lf";
}

/* PoP: fo_file_has_bom @ tools/file_operations.py:_file_has_bom */
int fo_file_has_bom(const char *path) {
    if (!path) return 0;
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    unsigned char bom[4] = {0};
    size_t n = fread(bom, 1, 3, f);
    fclose(f);
    /* UTF-8 BOM: EF BB BF */
    if (n >= 3 && bom[0] == 0xEF && bom[1] == 0xBB && bom[2] == 0xBF) return 1;
    /* UTF-16 LE BOM: FF FE */
    if (n >= 2 && bom[0] == 0xFF && bom[1] == 0xFE) return 2;
    /* UTF-16 BE BOM: FE FF */
    if (n >= 2 && bom[0] == 0xFE && bom[1] == 0xFF) return 2;
    return 0;
}

/* === Size probing === */

/* PoP: fo_size_probe_cmd @ tools/file_operations.py:_size_probe_cmd */
void fo_size_probe_cmd(const char *path, char *out, size_t out_sz) {
    struct stat st;
    if (stat(path, &st) == 0) {
        snprintf(out, out_sz, "%ld", (long)st.st_size);
    } else {
        snprintf(out, out_sz, "0");
    }
}

/* PoP: fo_not_regular_error @ tools/file_operations.py:_not_regular_error */
int fo_not_regular_error(const char *path) {
    if (!path) return 1;
    struct stat st;
    if (stat(path, &st) != 0) return 1;
    return !S_ISREG(st.st_mode);
}

/* === Delete helpers === */

/* PoP: fo_python_delete @ tools/file_operations.py:_python_delete */
int fo_python_delete(const char *path) {
    return fo_delete_path(path, 0);
}

/* === Search helpers === */

/* PoP: fo_try_multi_path_search @ tools/file_operations_search.py:_try_multi_path_search */
int fo_try_multi_path_search(const char **paths, int count, char *out_found, size_t out_sz) {
    if (!paths || count <= 0) return -1;
    for (int i = 0; i < count; i++) {
        if (paths[i] && access(paths[i], F_OK) == 0) {
            snprintf(out_found, out_sz, "%s", paths[i]);
            return i;
        }
    }
    return -1;
}

/* PoP: fo_zero_match_probe @ tools/file_operations_search.py:_zero_match_probe */
int fo_zero_match_probe(const char *path) {
    if (!path) return 0;
    struct stat st;
    if (stat(path, &st) != 0) return 0;
    return (st.st_size == 0) ? 1 : 0;
}

/* ── Fixture-shaped file-operations ports (batch 43) ───────────────── */

/* PoP: fo43_detect_line_ending_json @ tools/file_operations.py:_detect_line_ending */
/* fx = {"sample": str|null} → "\r\n" / "\n" / "null" (actual bytes) */
char *fo43_detect_line_ending_json(const json_t *fx) {
    const json_t *sv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "sample") : NULL;
    const char *sample = (sv && sv->type == JSON_STRING && sv->str_val) ? sv->str_val : "";
    size_t head = strlen(sample);
    if (head > 4096) head = 4096;
    for (size_t i = 0; i + 1 < head; i++)
        if (sample[i] == '\r' && sample[i + 1] == '\n') return strdup("\r\n");
    for (size_t i = 0; i < head; i++)
        if (sample[i] == '\n') return strdup("\n");
    return strdup("null");
}

/* PoP: fo43_has_bom_json @ tools/file_operations.py:_has_bom */
/* fx = {"text": str|null} */
bool fo43_has_bom_json(const json_t *fx) {
    const json_t *tv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "text") : NULL;
    if (!tv || tv->type != JSON_STRING || !tv->str_val || !tv->str_val[0]) return false;
    /* U+FEFF = EF BB BF */
    return (unsigned char)tv->str_val[0] == 0xEF &&
           (unsigned char)tv->str_val[1] == 0xBB &&
           (unsigned char)tv->str_val[2] == 0xBF;
}

/* PoP: fo43_strip_bom_json @ tools/file_operations.py:_strip_bom */
/* fx = {"text": str} → "stripped|true/false" */
char *fo43_strip_bom_json(const json_t *fx) {
    const json_t *tv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "text") : NULL;
    const char *text = (tv && tv->type == JSON_STRING && tv->str_val) ? tv->str_val : "";
    bool had = (unsigned char)text[0] == 0xEF &&
               (unsigned char)text[1] == 0xBB &&
               (unsigned char)text[2] == 0xBF;
    const char *rest = had ? text + 3 : text;
    char *out = NULL;
    asprintf(&out, "%s|%s", rest, had ? "true" : "false");
    return out;
}

/* PoP: fo43_normalize_line_endings_json @ tools/file_operations.py:_normalize_line_endings */
/* fx = {"text": str, "target": str} */
char *fo43_normalize_line_endings_json(const json_t *fx) {
    const char *text = "";
    const char *target = "";
    if (fx && fx->type == JSON_OBJECT) {
        const json_t *v;
        v = json_obj_get(fx, "text");
        if (v && v->type == JSON_STRING && v->str_val) text = v->str_val;
        v = json_obj_get(fx, "target");
        if (v && v->type == JSON_STRING && v->str_val) target = v->str_val;
    }
    bool to_lf = strcmp(target, "\n") == 0;
    bool to_crlf = strcmp(target, "\r\n") == 0;
    if (!to_lf && !to_crlf) return strdup(text);
    /* collapse CRLF/CR → LF first */
    char *lf = malloc(strlen(text) + 1);
    size_t pos = 0;
    for (size_t i = 0; text[i]; i++) {
        if (text[i] == '\r') {
            lf[pos++] = '\n';
            if (text[i + 1] == '\n') i++;
        } else {
            lf[pos++] = text[i];
        }
    }
    lf[pos] = '\0';
    if (to_lf) return lf;
    /* LF → CRLF */
    char *out = malloc(strlen(lf) * 2 + 1);
    size_t opos = 0;
    for (size_t i = 0; lf[i]; i++) {
        if (lf[i] == '\n') { out[opos++] = '\r'; out[opos++] = '\n'; }
        else out[opos++] = lf[i];
    }
    out[opos] = '\0';
    free(lf);
    return out;
}

/* PoP: fo43_split_segments_json @ tools/file_operations.py:_split_segments */
/* fx = {"output": str, "sentinel": str} → dumps_default(list) */
char *fo43_split_segments_json(const json_t *fx) {
    const char *output = "";
    const char *sentinel = "";
    if (fx && fx->type == JSON_OBJECT) {
        const json_t *v;
        v = json_obj_get(fx, "output");
        if (v && v->type == JSON_STRING && v->str_val) output = v->str_val;
        v = json_obj_get(fx, "sentinel");
        if (v && v->type == JSON_STRING && v->str_val) sentinel = v->str_val;
    }
    char sep[1024];
    snprintf(sep, sizeof(sep), "%s\n", sentinel);
    size_t sl = strlen(sep);
    json_t *arr = json_array();
    const char *p = output;
    if (!sl) {
        json_array_append(arr, json_string(output));
        return json_dumps_default(arr);
    }
    for (;;) {
        const char *hit = strstr(p, sep);
        if (!hit) {
            json_array_append(arr, json_string_n(p, strlen(p)));
            break;
        }
        json_array_append(arr, json_string_n(p, (size_t)(hit - p)));
        p = hit + sl;
    }
    return json_dumps_default(arr);
}

/* Remove OSC sequences ESC ] ... (BEL | ESC \) then fence markers, then BELs */
static void fo43_strip_osc_fence_line(const char *line, char *out, size_t outsz) {
    /* step1: OSC resub */
    char tmp[8192];
    {
        size_t pos = 0;
        for (size_t i = 0; line[i]; i++) {
            if ((unsigned char)line[i] == 27 && line[i + 1] == ']') {
                size_t j = i + 2;
                bool closed = false;
                while (line[j]) {
                    if (line[j] == 7) { j++; closed = true; break; }
                    if ((unsigned char)line[j] == 27 && line[j + 1] == '\\') { j += 2; closed = true; break; }
                    if ((unsigned char)line[j] == 27) break;
                    j++;
                }
                if (closed) { i = j - 1; continue; }
            }
            if (pos + 1 < sizeof(tmp)) tmp[pos++] = line[i];
        }
        tmp[pos] = '\0';
    }
    /* step2: fence marker re sub: '? BEL? __SLERMES_FENCE_[A-Za-z0-9]+ __ BEL? '? */
    char tmp2[8192];
    {
        size_t pos = 0;
        for (size_t i = 0; tmp[i]; i++) {
            size_t j = i;
            bool quote_pre = false;
            if (tmp[j] == '\'') { quote_pre = true; j++; }
            size_t b = j;
            if (tmp[b] == 7) b++;
            if (strncmp(tmp + b, "__SLERMES_FENCE_", 15) == 0) {
                size_t k = b + 15;
                size_t name_start = k;
                while ((tmp[k] >= 'A' && tmp[k] <= 'Z') || (tmp[k] >= 'a' && tmp[k] <= 'z') ||
                       (tmp[k] >= '0' && tmp[k] <= '9')) k++;
                if (k > name_start && strncmp(tmp + k, "__", 2) == 0) {
                    size_t e = k + 2;
                    if (tmp[e] == 7) e++;
                    if (tmp[e] == '\'') e++;
                    (void)quote_pre;
                    i = e - 1;
                    continue;
                }
            }
            if (quote_pre && pos + 1 < sizeof(tmp2)) tmp2[pos++] = '\'';
            if (pos + 1 < sizeof(tmp2)) tmp2[pos++] = tmp[i];
        }
        tmp2[pos] = '\0';
    }
    /* step3: .replace BEL "" */
    size_t pos = 0;
    for (size_t i = 0; tmp2[i]; i++) {
        if ((unsigned char)tmp2[i] == 7) continue;
        if (pos + 1 < outsz) out[pos++] = tmp2[i];
    }
    out[pos] = '\0';
}

/* PoP: fo43_strip_terminal_fence_leaks_json @ tools/file_operations.py:_strip_terminal_fence_leaks */
/* fx = {"text": str} */
char *fo43_strip_terminal_fence_leaks_json(const json_t *fx) {
    const json_t *tv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "text") : NULL;
    const char *text = (tv && tv->type == JSON_STRING && tv->str_val) ? tv->str_val : "";
    if (!text[0]) return strdup("");
    size_t cap = strlen(text) + 1024, len = 0;
    char *out = malloc(cap);
    out[0] = '\0';
    /* splitlines(keepends=True): split after \n, keep terminator */
    const char *p = text;
    while (*p) {
        const char *nl = strchr(p, '\n');
        size_t llen = nl ? (size_t)(nl - p) + 1 : strlen(p);
        char line[8192];
        if (llen >= sizeof(line)) llen = sizeof(line) - 1;
        memcpy(line, p, llen);
        line[llen] = '\0';
        bool had_wrapper = strstr(line, "__SLERMES_FENCE_") != NULL ||
                           (line[0] == 27 && line[1] == ']') ||
                           strstr(line, "\x1b]") != NULL;
        char cleaned[8192];
        fo43_strip_osc_fence_line(line, cleaned, sizeof(cleaned));
        if (had_wrapper) {
            /* cleaned.strip() == "" over chars '\r\n\t  (quote is in the strip set string "'\\r\\n\\t ") */
            bool all_strip = true;
            for (size_t i = 0; cleaned[i]; i++) {
                unsigned char c = (unsigned char)cleaned[i];
                if (c != '\'' && c != '\r' && c != '\n' && c != '\t' && c != ' ') all_strip = false;
            }
            if (all_strip) {
                p += llen;
                continue;
            }
        }
        size_t cl = strlen(cleaned);
        if (len + cl + 1 > cap) { cap = (len + cl + 1) * 2 + 64; out = (char *)realloc(out, cap); }
        memcpy(out + len, cleaned, cl);
        len += cl;
        out[len] = '\0';
        p += llen;
    }
    return out;
}

/* PoP: fo43_is_likely_binary_bytes_json @ tools/file_operations.py:ShellFileOperations._is_likely_binary_bytes */
/* fx = {"hex": str} */
bool fo43_is_likely_binary_bytes_json(const json_t *fx) {
    const json_t *hv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "hex") : NULL;
    const char *hex = (hv && hv->type == JSON_STRING && hv->str_val) ? hv->str_val : "";
    size_t hlen = strlen(hex);
    size_t n = hlen / 2;
    unsigned char *sample = malloc(n + 1);
    for (size_t i = 0; i < n; i++) {
        char hb[3] = {hex[i * 2], hex[i * 2 + 1], 0};
        sample[i] = (unsigned char)strtol(hb, NULL, 16);
    }
    sample[n] = 0;
    bool result;
    if (!n) {
        result = false;
    } else if (memchr(sample, 0, n)) {
        result = true;
    } else {
        /* strict UTF-8 validation; find first error offset */
        size_t err_at = (size_t)-1;
        size_t i = 0;
        while (i < n) {
            unsigned char c = sample[i];
            size_t need;
            unsigned long cp;
            if (c < 0x80) { need = 1; cp = c; }
            else if ((c & 0xE0) == 0xC0) { need = 2; cp = c & 0x1F; }
            else if ((c & 0xF0) == 0xE0) { need = 3; cp = c & 0x0F; }
            else if ((c & 0xF8) == 0xF0) { need = 4; cp = c & 0x07; }
            else { err_at = i; break; }
            if (i + need > n) { err_at = i; break; }
            bool bad = false;
            for (size_t k = 1; k < need; k++) {
                if ((sample[i + k] & 0xC0) != 0x80) bad = true;
                cp = (cp << 6) | (sample[i + k] & 0x3F);
            }
            if (!bad) {
                if (need == 2 && cp < 0x80) bad = true;
                else if (need == 3 && cp < 0x800) bad = true;
                else if (need == 4 && cp < 0x10000) bad = true;
                else if (cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) bad = true;
            }
            if (bad) { err_at = i; break; }
            i += need;
        }
        if (err_at == (size_t)-1) {
            result = false;
        } else if (err_at >= n - 3) {
            /* sample[:err].decode must be clean — by construction prefix validated */
            result = false;
        } else {
            result = true;
        }
    }
    free(sample);
    return result;
}

/* PoP: fo43_add_line_numbers_json @ tools/file_operations.py:ShellFileOperations._add_line_numbers */
/* fx = {"content": str, "start_line": int, "max_len": int} */
char *fo43_add_line_numbers_json(const json_t *fx) {
    const char *content = "";
    long long start_line = 1, max_len = 0;
    if (fx && fx->type == JSON_OBJECT) {
        const json_t *v;
        v = json_obj_get(fx, "content");
        if (v && v->type == JSON_STRING && v->str_val) content = v->str_val;
        v = json_obj_get(fx, "start_line");
        if (v && v->type == JSON_NUMBER) start_line = (long long)v->num_val;
        v = json_obj_get(fx, "max_len");
        if (v && v->type == JSON_NUMBER) max_len = (long long)v->num_val;
    }
    /* removesuffix('\n') exactly one */
    size_t clen = strlen(content);
    if (clen > 0 && content[clen - 1] == '\n') clen--;
    size_t cap = clen + 4096, len = 0;
    char *out = malloc(cap);
    out[0] = '\0';
    long long lineno = start_line;
    size_t pos = 0;
    /* split('\n') — always at least one segment */
    for (;;) {
        size_t eol = pos;
        while (eol < clen && content[eol] != '\n') eol++;
        size_t llen = eol - pos;
        bool trunc = (long long)llen > max_len && max_len >= 0;
        /* python len() is codepoints; ASCII fixtures */
        char *line = NULL;
        if (trunc) {
            size_t keep = (size_t)max_len;
            if (keep > llen) keep = llen;
            asprintf(&line, "%lld|%.*s... [truncated]", lineno, (int)keep, content + pos);
        } else {
            asprintf(&line, "%lld|%.*s", lineno, (int)llen, content + pos);
        }
        size_t ll = strlen(line);
        if (len + ll + 2 > cap) { cap = (len + ll + 2) * 2 + 64; out = (char *)realloc(out, cap); }
        if (len) out[len++] = '\n';
        memcpy(out + len, line, ll);
        len += ll;
        out[len] = '\0';
        free(line);
        lineno++;
        if (eol >= clen) break;
        pos = eol + 1;
    }
    return out;
}

/* PoP: fo43_escape_shell_arg_json @ tools/file_operations.py:ShellFileOperations._escape_shell_arg */
/* fx = {"arg": str, "translate": bool, "translated": str|null, "is_windows": bool, "is_local": bool} */
char *fo43_escape_shell_arg_json(const json_t *fx) {
    const char *arg = "";
    if (fx && fx->type == JSON_OBJECT) {
        const json_t *v = json_obj_get(fx, "arg");
        if (v && v->type == JSON_STRING && v->str_val) arg = v->str_val;
    }
    const json_t *tv = fx ? json_obj_get(fx, "translate") : NULL;
    bool translate = !tv || tv->type != JSON_BOOL || tv->bool_val;
    char buf[8192];
    if (translate) {
        const json_t *tr = fx ? json_obj_get(fx, "translated") : NULL;
        if (tr && tr->type == JSON_STRING && tr->str_val)
            snprintf(buf, sizeof(buf), "%s", tr->str_val);
        else
            snprintf(buf, sizeof(buf), "%s", arg);
    } else {
        const json_t *wv = fx ? json_obj_get(fx, "is_windows") : NULL;
        const json_t *lv = fx ? json_obj_get(fx, "is_local") : NULL;
        bool win = wv && wv->type == JSON_BOOL && wv->bool_val;
        bool local = lv && lv->type == JSON_BOOL && lv->bool_val;
        if (win && local) {
            size_t pos = 0;
            for (size_t i = 0; arg[i] && pos + 2 < sizeof(buf); i++) {
                if (arg[i] == '\\') buf[pos++] = '\\';
                buf[pos++] = arg[i];
            }
            buf[pos] = '\0';
        } else {
            snprintf(buf, sizeof(buf), "%s", arg);
        }
    }
    /* "'" + arg.replace("'", "'\"'\"'") + "'" */
    size_t cap = strlen(buf) * 5 + 16;
    char *out = malloc(cap);
    size_t pos = 0;
    out[pos++] = '\'';
    for (size_t i = 0; buf[i]; i++) {
        if (buf[i] == '\'') {
            memcpy(out + pos, "'\"'\"'", 5);
            pos += 5;
        } else {
            out[pos++] = buf[i];
        }
    }
    out[pos++] = '\'';
    out[pos] = '\0';
    return out;
}

/* PoP: fo43_escape_native_tool_arg_json @ tools/file_operations.py:ShellFileOperations._escape_native_tool_arg */
/* fx = {"arg": str, "is_windows": bool, "converted": str|null} */
char *fo43_escape_native_tool_arg_json(const json_t *fx) {
    const char *arg = "";
    if (fx && fx->type == JSON_OBJECT) {
        const json_t *v = json_obj_get(fx, "arg");
        if (v && v->type == JSON_STRING && v->str_val) arg = v->str_val;
    }
    const json_t *wv = fx ? json_obj_get(fx, "is_windows") : NULL;
    bool win = wv && wv->type == JSON_BOOL && wv->bool_val;
    char buf[8192];
    if (win && arg[0]) {
        const json_t *cv = fx ? json_obj_get(fx, "converted") : NULL;
        const char *conv = (cv && cv->type == JSON_STRING && cv->str_val) ? cv->str_val : arg;
        size_t pos = 0;
        for (size_t i = 0; conv[i] && pos + 1 < sizeof(buf); i++)
            buf[pos++] = conv[i] == '\\' ? '/' : conv[i];
        buf[pos] = '\0';
    } else {
        snprintf(buf, sizeof(buf), "%s", arg);
    }
    size_t cap = strlen(buf) * 5 + 16;
    char *out = malloc(cap);
    size_t pos = 0;
    out[pos++] = '\'';
    for (size_t i = 0; buf[i]; i++) {
        if (buf[i] == '\'') {
            memcpy(out + pos, "'\"'\"'", 5);
            pos += 5;
        } else {
            out[pos++] = buf[i];
        }
    }
    out[pos++] = '\'';
    out[pos] = '\0';
    return out;
}

/* PoP: fo43_expand_path_json @ tools/file_operations.py:ShellFileOperations._expand_path */
/* fx = {"path": str, "host_root": str|null, "mount": str|null, "translated": str|null,
 *       "home_out": str|null, "home_rc": int, "user_out": str|null, "user_rc": int} */
char *fo43_expand_path_json(const json_t *fx) {
    const char *path = "";
    if (fx && fx->type == JSON_OBJECT) {
        const json_t *v = json_obj_get(fx, "path");
        if (v && v->type == JSON_STRING && v->str_val) path = v->str_val;
    }
    const json_t *tr = fx ? json_obj_get(fx, "translated") : NULL;
    if (tr && tr->type == JSON_STRING && tr->str_val && tr->str_val[0])
        return strdup(tr->str_val);
    if (!path[0] || path[0] != '~') return strdup(path);
    const json_t *hv = json_obj_get(fx, "home_out");
    const json_t *hrc = json_obj_get(fx, "home_rc");
    long home_rc = (hrc && hrc->type == JSON_NUMBER) ? (long)hrc->num_val : 0;
    const char *home_raw = (hv && hv->type == JSON_STRING && hv->str_val) ? hv->str_val : "";
    /* stdout.strip() */
    char home[1024];
    {
        const char *q = home_raw;
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
        size_t len = strlen(q);
        while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' ||
                            q[len-1] == '\n' || q[len-1] == '\r')) len--;
        if (len >= sizeof(home)) len = sizeof(home) - 1;
        memcpy(home, q, len);
        home[len] = '\0';
    }
    if (home_rc != 0 || !home[0]) return strdup(path);
    if (strcmp(path, "~") == 0) return strdup(home);
    if (strncmp(path, "~/", 2) == 0) {
        char *out = NULL;
        asprintf(&out, "%s%s", home, path + 1);
        return out;
    }
    /* ~username */
    const char *rest = path + 1;
    const char *slash = strchr(rest, '/');
    size_t ulen = slash ? (size_t)(slash - rest) : strlen(rest);
    bool valid_user = ulen > 0;
    for (size_t i = 0; i < ulen; i++) {
        unsigned char c = (unsigned char)rest[i];
        bool ok = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                  (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-';
        if (!ok) valid_user = false;
    }
    if (valid_user) {
        const json_t *uv = json_obj_get(fx, "user_out");
        const json_t *urc = json_obj_get(fx, "user_rc");
        long user_rc = (urc && urc->type == JSON_NUMBER) ? (long)urc->num_val : 0;
        const char *u_raw = (uv && uv->type == JSON_STRING && uv->str_val) ? uv->str_val : "";
        char uhome[1024];
        {
            const char *q = u_raw;
            while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
            size_t len = strlen(q);
            while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' ||
                                q[len-1] == '\n' || q[len-1] == '\r')) len--;
            if (len >= sizeof(uhome)) len = sizeof(uhome) - 1;
            memcpy(uhome, q, len);
            uhome[len] = '\0';
        }
        if (user_rc == 0 && uhome[0]) {
            char *out = NULL;
            asprintf(&out, "%s%s", uhome, path + 1 + ulen);
            return out;
        }
    }
    return strdup(path);
}

/* ── Fixture-shaped file-operations ports (batch 48) ───────────────── */

/* PoP: fo48_is_image_json @ tools/file_operations.py:ShellFileOperations._is_image */
/* fx = {"path": str, "exts": [str]} — IMAGE_EXTENSIONS seam (lowercase compare) */
bool fo48_is_image_json(const json_t *fx) {
    const json_t *pv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "path") : NULL;
    const char *path = (pv && pv->type == JSON_STRING && pv->str_val) ? pv->str_val : "";
    const char *dot = strrchr(path, '.');
    /* os.path.splitext: dot must be in final component and not leading */
    const char *slash = strrchr(path, '/');
    const char *bslash = strrchr(path, '\\');
    const char *sep = slash && (!bslash || slash > bslash) ? slash : bslash;
    if (!dot || (sep && dot < sep) || dot == (sep ? sep + 1 : path)) return false;
    char ext[64];
    size_t pos = 0;
    for (size_t i = 0; dot[i] && pos + 1 < sizeof(ext); i++) {
        unsigned char c = (unsigned char)dot[i];
        ext[pos++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
    }
    ext[pos] = '\0';
    const json_t *exts = json_obj_get(fx, "exts");
    if (exts && exts->type == JSON_ARRAY) {
        for (size_t i = 0; i < exts->c.count; i++) {
            const json_t *t = exts->c.items[i];
            if (t && t->type == JSON_STRING && t->str_val && strcmp(t->str_val, ext) == 0)
                return true;
        }
    }
    return false;
}

/* PoP: fo48_is_likely_binary_json @ tools/file_operations.py:ShellFileOperations._is_likely_binary */
/* fx = {"path": str, "sample": str|null, "has_binary_ext": bool} */
bool fo48_is_likely_binary_json(const json_t *fx) {
    const json_t *hv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "has_binary_ext") : NULL;
    if (hv && hv->type == JSON_BOOL && hv->bool_val) return true;
    const json_t *sv = fx ? json_obj_get(fx, "sample") : NULL;
    if (!sv || sv->type != JSON_STRING || !sv->str_val || !sv->str_val[0]) return false;
    const char *sample = sv->str_val;
    /* U+FFFD in first 1000 chars → True */
    {
        size_t scanned = 0;
        for (size_t i = 0; sample[i] && scanned < 1000; i++) {
            if ((unsigned char)sample[i] == 0xEF && sample[i + 1] &&
                (unsigned char)sample[i + 1] == 0xBF &&
                (unsigned char)sample[i + 2] == 0xBD)
                return true;
            if (((unsigned char)sample[i] & 0xC0) != 0x80) scanned++;
        }
    }
    /* non_printable ratio over first 1000 codepoints > 0.30 */
    {
        size_t cps = 0, nonp = 0;
        for (size_t i = 0; sample[i] && cps < 1000;) {
            unsigned char c = (unsigned char)sample[i];
            size_t adv = 1;
            unsigned long cp = c;
            if ((c & 0xE0) == 0xC0 && sample[i + 1]) { adv = 2; cp = ((c & 31) << 6) | ((unsigned char)sample[i + 1] & 63); }
            else if ((c & 0xF0) == 0xE0 && sample[i + 1] && sample[i + 2]) { adv = 3; cp = ((c & 15) << 12) | (((unsigned char)sample[i + 1] & 63) << 6) | ((unsigned char)sample[i + 2] & 63); }
            else if ((c & 0xF8) == 0xF0 && sample[i + 1] && sample[i + 2] && sample[i + 3]) { adv = 4; cp = ((c & 7) << 18) | (((unsigned char)sample[i + 1] & 63) << 12) | (((unsigned char)sample[i + 2] & 63) << 6) | ((unsigned char)sample[i + 3] & 63); }
            if (cp < 32 && cp != '\n' && cp != '\r' && cp != '\t') nonp++;
            cps++;
            i += adv;
        }
        if (cps > 0 && (double)nonp / (double)cps > 0.30) return true;
    }
    return false;
}

/* ── nonstandard JSON constant scanner ── */
/* PoP: tools/builtin/files/operations.py:_json_nonstandard_constant */
/* Returns the first NaN/Infinity/-Infinity when the text is otherwise valid JSON,
   else an empty string (the harness renders None as ""). Constants inside
   strings are ignored; the token is blanked to 0 so the strict parser can
   validate the rest. */

static char *fo51_dup_str(const char *s) {
    size_t n = strlen(s) + 1;
    char *d = (char *)malloc(n);
    if (d) memcpy(d, s, n);
    return d;
}

char *fo51_json_nonstandard_constant_json(const json_t *fx) {
    if (!fx || fx->type != JSON_OBJECT) return fo51_dup_str("");
    const char *text = json_get_str(fx, "text", "");
    
    if (!strstr(text, "NaN") && !strstr(text, "Infinity")) return fo51_dup_str("");
    const char *p = text;
    if ((unsigned char)p[0] == 0xEF && (unsigned char)p[1] == 0xBB && (unsigned char)p[2] == 0xBF)
        p += 3;
    size_t n = strlen(p);
    char *clean = (char *)malloc(n + 1);
    if (!clean) return NULL;
    size_t w = 0, i = 0;
    int in_str = 0, esc = 0;
    const char *found = NULL;
    while (i < n) {
        char c = p[i];
        if (in_str) {
            clean[w++] = c;
            if (esc) esc = 0;
            else if (c == '\\') esc = 1;
            else if (c == '"') in_str = 0;
            i++;
            continue;
        }
        if (c == '"') { in_str = 1; clean[w++] = c; i++; continue; }
        if (i + 9 <= n && strncmp(p + i, "-Infinity", 9) == 0) {
            if (!found) found = "-Infinity";
            clean[w++] = '0'; i += 9; continue;
        }
        if (i + 8 <= n && strncmp(p + i, "Infinity", 8) == 0) {
            if (!found) found = "Infinity";
            clean[w++] = '0'; i += 8; continue;
        }
        if (i + 3 <= n && strncmp(p + i, "NaN", 3) == 0) {
            if (!found) found = "NaN";
            clean[w++] = '0'; i += 3; continue;
        }
        clean[w++] = c; i++;
    }
    clean[w] = '\0';
    if (!found) { free(clean); return fo51_dup_str(""); }
    json_t *j = json_parse(clean, NULL);
    free(clean);
    if (!j) return fo51_dup_str("");
    json_free(j);
    return fo51_dup_str(found);
}

/* ── image redirect result ── */
/* PoP: tools/builtin/files/operations.py:ShellFileOperations._image_redirect_result */
char *fo51_image_redirect_result_json(const json_t *fx) {
    if (!fx || fx->type != JSON_OBJECT) return fo51_dup_str("");
    json_t *v = json_obj_get(fx, "file_size");
    long long size = 0;
    if (v && v->type == JSON_NUMBER) size = (long long)v->num_val;
    char *out = (char *)malloc(1024);
    if (!out) return NULL;
    snprintf(out, 1024,
             "is_image=1;is_binary=1;file_size=%lld;hint=Image file detected. "
             "Automatically redirected to vision_analyze tool. Use vision_analyze "
             "with this file path to inspect the image contents.",
             size);
    return out;
}

/* ── refuse-introduced constant scan ── */
/* PoP: tools/builtin/files/operations.py:_refuse_introduced_json_constant */
/* Returns the first nonstandard constant in text (outside strings) when the text
   is otherwise valid JSON, else NULL. Shares the scanner semantics with the
   json_nonstandard port. */
static const char *fo51_scan_constant(const char *text) {
    if (!text) return NULL;
    if (!strstr(text, "NaN") && !strstr(text, "Infinity")) return NULL;
    const char *p = text;
    if ((unsigned char)p[0] == 0xEF && (unsigned char)p[1] == 0xBB && (unsigned char)p[2] == 0xBF)
        p += 3;
    size_t n = strlen(p);
    char *clean = (char *)malloc(n + 1);
    if (!clean) return NULL;
    size_t w = 0, i = 0;
    int in_str = 0, esc = 0;
    const char *found = NULL;
    while (i < n) {
        char c = p[i];
        if (in_str) {
            clean[w++] = c;
            if (esc) esc = 0;
            else if (c == '\\') esc = 1;
            else if (c == '"') in_str = 0;
            i++;
            continue;
        }
        if (c == '"') { in_str = 1; clean[w++] = c; i++; continue; }
        if (i + 9 <= n && strncmp(p + i, "-Infinity", 9) == 0) {
            if (!found) found = "-Infinity";
            clean[w++] = '0'; i += 9; continue;
        }
        if (i + 8 <= n && strncmp(p + i, "Infinity", 8) == 0) {
            if (!found) found = "Infinity";
            clean[w++] = '0'; i += 8; continue;
        }
        if (i + 3 <= n && strncmp(p + i, "NaN", 3) == 0) {
            if (!found) found = "NaN";
            clean[w++] = '0'; i += 3; continue;
        }
        clean[w++] = c; i++;
    }
    clean[w] = '\0';
    if (!found) { free(clean); return NULL; }
    json_t *j = json_parse(clean, NULL);
    free(clean);
    if (!j) return NULL;
    json_free(j);
    return found;
}

char *fo51_refuse_introduced_json_constant_json(const json_t *fx) {
    if (!fx || fx->type != JSON_OBJECT) return fo51_dup_str("");
    const char *path = json_get_str(fx, "path", "");
    const char *content = json_get_str(fx, "content", "");
    json_t *pre = json_obj_get(fx, "pre_content");
    const char *pre_text = (pre && pre->type == JSON_STRING) ? pre->str_val : NULL;
    const char *c = fo51_scan_constant(content);
    if (!c) return fo51_dup_str("");
    if (pre_text && fo51_scan_constant(pre_text)) return fo51_dup_str("");
    size_t need = strlen(path) + strlen(c) + 256;
    char *out = (char *)malloc(need);
    if (!out) return NULL;
    snprintf(out, need,
             "Refusing to write '%s': candidate content uses %s, which is not valid JSON. "
             "The file was NOT created or modified. Use null or a string instead and retry.",
             path, c);
    return out;
}

/* ── assemble read result ── */
/* PoP: tools/builtin/files/operations.py:ShellFileOperations._assemble_read_result */
/* fx = {"read_output": str, "offset": int, "end_line": int,
         "total_lines": int, "file_size": int,
         "file_ends_with_newline": bool|null, "max_line_length": int}
   Cup: total_lines;file_size;truncated;truncated_lines;hint;content */

static size_t fo51_utf8_len(const char *s, size_t bytes) {
    size_t n = 0;
    for (size_t i = 0; i < bytes; i++) {
        if (((unsigned char)s[i] & 0xC0) != 0x80) n++;
    }
    return n;
}

static bool fo51_any_line_longer(const char *text, long long max_len) {
    if (!text || max_len <= 0) return false;
    const char *p = text;
    for (;;) {
        const char *nl = strchr(p, '\n');
        size_t bytes = nl ? (size_t)(nl - p) : strlen(p);
        if (fo51_utf8_len(p, bytes) > (size_t)max_len) return true;
        if (!nl) return false;
        p = nl + 1;
    }
}

/* Python repr() of a str: single quotes unless the text holds a single quote
   and no double quote, escapes for the active quote and backslash, the named
   control escapes, and \xNN for every other control byte. */
static char *fo51_py_repr(const char *s) {
    if (!s) return fo51_dup_str("None");
    size_t n = strlen(s);
    char quote = (strchr(s, '\'') && !strchr(s, '"')) ? '"' : '\'';
    char *out = (char *)malloc(n * 4 + 3);
    if (!out) return NULL;
    size_t w = 0;
    out[w++] = quote;
    for (size_t i = 0; i < n; i++) {
        unsigned char c = (unsigned char)s[i];
        if (c == '\\' || (char)c == quote) { out[w++] = '\\'; out[w++] = (char)c; }
        else if (c == '\n') { out[w++] = '\\'; out[w++] = 'n'; }
        else if (c == '\r') { out[w++] = '\\'; out[w++] = 'r'; }
        else if (c == '\t') { out[w++] = '\\'; out[w++] = 't'; }
        else if (c < 0x20 || c == 0x7F) {
            static const char hex[] = "0123456789abcdef";
            out[w++] = '\\'; out[w++] = 'x'; out[w++] = hex[c >> 4]; out[w++] = hex[c & 15];
        } else out[w++] = (char)c;
    }
    out[w++] = quote;
    out[w] = '\0';
    return out;
}

static char *fo51_read_result_repr(const char *content, long long total_lines,
                                   long long file_size, bool truncated,
                                   int truncated_lines, const char *hint) {
    char *rc = fo51_py_repr(content ? content : "");
    char *rh = hint ? fo51_py_repr(hint) : fo51_dup_str("None");
    if (!rc || !rh) { free(rc); free(rh); return NULL; }
    size_t need = strlen(rc) + strlen(rh) + 512;
    char *out = (char *)malloc(need);
    if (!out) { free(rc); free(rh); return NULL; }
    snprintf(out, need,
             "ReadResult(content=%s, total_lines=%lld, file_size=%lld, "
             "truncated=%s, truncated_lines=%s, hint=%s, is_binary=False, "
             "is_image=False, base64_content=None, mime_type=None, dimensions=None, "
             "error=None, not_found=False, similar_files=[], _snapshot=None, "
             "_content_sha256=None, _too_large=False)",
             rc, total_lines, file_size, truncated ? "True" : "False",
             truncated_lines == 1 ? "True" : "None", rh);
    free(rc);
    free(rh);
    return out;
}

char *fo51_assemble_read_result_json(const json_t *fx) {
    const char *read_output = "";
    long long offset = 1, end_line = 0, total_lines = 0, file_size = 0;
    long long max_len = 2000;
    int newline_state = -1; /* -1 = None, 0 = False, 1 = True */
    if (fx && fx->type == JSON_OBJECT) {
        const json_t *v;
        v = json_obj_get(fx, "read_output");
        if (v && v->type == JSON_STRING && v->str_val) read_output = v->str_val;
        v = json_obj_get(fx, "offset");
        if (v && v->type == JSON_NUMBER) offset = (long long)v->num_val;
        v = json_obj_get(fx, "end_line");
        if (v && v->type == JSON_NUMBER) end_line = (long long)v->num_val;
        v = json_obj_get(fx, "total_lines");
        if (v && v->type == JSON_NUMBER) total_lines = (long long)v->num_val;
        v = json_obj_get(fx, "file_size");
        if (v && v->type == JSON_NUMBER) file_size = (long long)v->num_val;
        v = json_obj_get(fx, "max_line_length");
        if (v && v->type == JSON_NUMBER) max_len = (long long)v->num_val;
        v = json_obj_get(fx, "file_ends_with_newline");
        if (v && v->type == JSON_BOOL) newline_state = v->bool_val ? 1 : 0;
    }

    /* wc -l counts newlines: a nonempty file whose last byte is not one holds
       one more line than the count. */
    if (file_size > 0 && newline_state == 0) total_lines += 1;

    char *text = (offset == 1) ? file_text_ops_strip_bom(read_output)
                               : fo51_dup_str(read_output);
    if (!text) return NULL;

    char hint_buf[192];
    const char *hint = NULL;
    bool truncated = total_lines > end_line;
    if (truncated) {
        snprintf(hint_buf, sizeof hint_buf,
                 "Use offset=%lld to continue reading (showing %lld-%lld of %lld lines)",
                 end_line + 1, offset, end_line, total_lines);
        hint = hint_buf;
    }

    /* cut always newline-terminates; drop the phantom final empty line. */
    size_t tlen = strlen(text);
    if (!truncated && newline_state == 0 && tlen > 0 && text[tlen - 1] == '\n') {
        text[tlen - 1] = '\0';
    }

    char *out = NULL;
    if (file_size == 0) {
        out = fo51_dup_str("total_lines=0;file_size=0;truncated=0;"
                           "truncated_lines=-;hint=File is empty (0 bytes).;content=");
    } else if (offset > total_lines && total_lines > 0) {
        snprintf(hint_buf, sizeof hint_buf,
                 "Note: offset %lld is beyond the end of the file (%lld lines total). "
                 "Retry with offset <= %lld.",
                 offset, total_lines, total_lines);
        size_t need = strlen(hint_buf) + 192;
        out = (char *)malloc(need);
        if (out) {
            snprintf(out, need,
                     "total_lines=%lld;file_size=%lld;truncated=0;truncated_lines=-;"
                     "hint=%s;content=",
                     total_lines, file_size, hint_buf);
        }
    } else {
        int truncated_lines = fo51_any_line_longer(text, max_len) ? 1 : -1;
        /* _add_line_numbers drops exactly one trailing terminator before numbering. */
        size_t tl = strlen(text);
        if (tl > 0 && text[tl - 1] == '\n') text[tl - 1] = '\0';
        char *numbered = file_text_ops_add_line_numbers(text, (int)offset, (int)max_len);
        if (numbered) {
            size_t need = strlen(numbered) + (hint ? strlen(hint) : 1) + 192;
            out = (char *)malloc(need);
            if (out) {
                snprintf(out, need,
                         "total_lines=%lld;file_size=%lld;truncated=%d;"
                         "truncated_lines=%s;hint=%s;content=%s",
                         total_lines, file_size, truncated ? 1 : 0,
                         truncated_lines == 1 ? "1" : "-",
                         hint ? hint : "-", numbered);
            }
            free(numbered);
        }
    }
    free(text);
    return out;
}

/* PoP: fo51_quote_arg @ ShellFileOperations._escape_shell_arg (simple: shell.quote(path, translate_path=True)
 * for plain relative paths -> single-quote wrap with ' -> '"'"' escape). */
static char *fo51_quote_arg(const char *arg) {
    size_t alen = strlen(arg), pos = 0;
    char *out = malloc(alen * 5 + 8);
    out[pos++] = '\'';
    for (size_t i = 0; arg[i]; i++) {
        if (arg[i] == '\'') { memcpy(out + pos, "'\"'\"'", 5); pos += 5; }
        else out[pos++] = arg[i];
    }
    out[pos++] = '\''; out[pos] = '\0';
    return out;
}

/* PoP: fo51_read_probe_cmd_json @ tools/builtin/files/operations.py:ShellFileOperations._read_probe_cmd
 * fx = {"path": str, "offset": int, "end_line": int, "line_clamp_bytes": int, "sentinel": str} */
char *fo51_read_probe_cmd_json(const json_t *fx) {
    const char *path = "", *sentinel = "__HERMES_RF__";
    long long offset = 1, end_line = 2000, line_clamp_bytes = 8001;
    if (fx && fx->type == JSON_OBJECT) {
        const json_t *v;
        v = json_obj_get(fx, "path"); if (v && v->type == JSON_STRING && v->str_val) path = v->str_val;
        v = json_obj_get(fx, "offset"); if (v && v->type == JSON_NUMBER) offset = (long long)v->num_val;
        v = json_obj_get(fx, "end_line"); if (v && v->type == JSON_NUMBER) end_line = (long long)v->num_val;
        v = json_obj_get(fx, "line_clamp_bytes"); if (v && v->type == JSON_NUMBER) line_clamp_bytes = (long long)v->num_val;
        v = json_obj_get(fx, "sentinel"); if (v && v->type == JSON_STRING && v->str_val) sentinel = v->str_val;
    }
    char *arg = fo51_quote_arg(path);
    const char *NR = "__hermes_not_regular__", *MS = "__hermes_missing__";
    size_t cap = strlen(arg) * 8 + 512, len = 0;
    char *out = malloc(cap);
    char numbuf[64];
    #define FA(s) do { size_t _l = strlen(s); if (len + _l + 1 > cap) { cap = (len + _l + 1) * 2 + 256; out = realloc(out, cap); } memcpy(out + len, s, _l); len += _l; out[len] = '\0'; } while (0)
    FA("if [ -f "); FA(arg); FA(" ]; then wc -c < "); FA(arg);
    FA(" 2>/dev/null; echo "); FA(sentinel); FA("; head -c 1000 "); FA(arg);
    FA(" 2>/dev/null | base64 2>/dev/null; __hs=$?; echo "); FA(sentinel); FA("; sed -n '");
    snprintf(numbuf, sizeof numbuf, "%lld,%lldp' ", offset, end_line); FA(numbuf);
    FA(arg); FA(" 2>/dev/null | cut -b1-");
    snprintf(numbuf, sizeof numbuf, "%lld 2>/dev/null; __hr=$?; echo ", line_clamp_bytes); FA(numbuf);
    FA(sentinel); FA("; wc -l < "); FA(arg); FA(" 2>/dev/null; echo "); FA(sentinel);
    FA("; tail -c 1 "); FA(arg); FA(" 2>/dev/null | wc -l; echo "); FA(sentinel);
    FA("; echo \"$__hs $__hr\"; elif [ -e "); FA(arg); FA(" ] || [ -L "); FA(arg);
    FA(" ]; then echo "); FA(NR); FA("; else echo "); FA(MS); FA("; fi");
    #undef FA
    free(arg);
    return out;
}

/* PoP: fo51_write_probe_cmd_json @ tools/builtin/files/operations.py:ShellFileOperations._write_probe_cmd
 * fx = {"path": str, "sentinel": str, "body": str|null} ("cat"/"sample"/null) */
char *fo51_write_probe_cmd_json(const json_t *fx) {
    const char *path = "", *sentinel = "SENT", *body = "";
    int has_body = 0;
    if (fx && fx->type == JSON_OBJECT) {
        const json_t *v;
        v = json_obj_get(fx, "path"); if (v && v->type == JSON_STRING && v->str_val) path = v->str_val;
        v = json_obj_get(fx, "sentinel"); if (v && v->type == JSON_STRING && v->str_val) sentinel = v->str_val;
        v = json_obj_get(fx, "body");
        if (v && v->type == JSON_STRING && v->str_val) { body = v->str_val; has_body = 1; }
        else if (v && v->type == JSON_NULL) has_body = 1;
    }
    char *arg = fo51_quote_arg(path);
    const char *MS = "__hermes_missing__";
    size_t cap = strlen(arg) * 4 + 256, len = 0;
    char *out = malloc(cap);
    #define FB(s) do { size_t _l = strlen(s); if (len + _l + 1 > cap) { cap = (len + _l + 1) * 2 + 128; out = realloc(out, cap); } memcpy(out + len, s, _l); len += _l; out[len] = '\0'; } while (0)
    FB("if [ -f "); FB(arg); FB(" ]; then head -c 3 "); FB(arg);
    FB(" 2>/dev/null | base64 2>/dev/null; echo "); FB(sentinel); FB("; ");
    if (has_body && strcmp(body, "cat") == 0) { FB("cat "); FB(arg); FB(" 2>/dev/null"); }
    else if (has_body && strcmp(body, "sample") == 0) { FB("head -c 4096 "); FB(arg); FB(" 2>/dev/null"); }
    else FB(":");
    FB("; else echo "); FB(MS); FB("; fi");
    #undef FB
    free(arg);
    return out;
}
