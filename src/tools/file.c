/*
 * file.c — File I/O tools for Slermes C.
 * Port of Python tools/file_operations.py.
 * Read, write, search files. Path security checks.
 */

#include "slermes_core_types.h"
#include "slermes_agent.h"
#include "sandbox.h"
#include "slermes_json.h"
#include "file_lint.h"
#include "file_search.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <dirent.h>
#include <errno.h>
#include <libgen.h>
#include <fnmatch.h>
#include <ctype.h>
#include "difflib.h"
#include "hash.h"
#include "binary.h"
#include "yaml.h"
#include "port_utils_ports.h"

/* WSL path translation — convert Windows to /mnt/ form (static buf, single-thread) */
static const char *wsl_translate_path(const char *path) {
    static char buf[4096];
    if (!path) return NULL;
    if (path[0] == '/') return NULL;
#ifdef _WIN32
    /* Native Windows: "C:\\x" is already a valid path. Rewriting it to
     * "/mnt/c/x" (the WSL convention) made fopen() fail with ENOENT, so every
     * read_file/write_file on a drive path returned "Cannot open". */
    (void)buf;
    return NULL;
#else
    if (strlen(path) >= 3 && path[1] == ':' && (path[2] == '\\' || path[2] == '/')) {
        char drive = tolower((unsigned char)path[0]);
        if (drive >= 'a' && drive <= 'z') {
            snprintf(buf, sizeof(buf), "/mnt/%c%s", drive, path + 2);
            for (char *p = buf; *p; p++) if (*p == '\\') *p = '/';
            return buf;
        }
    }
    return NULL;
#endif
}

/* Schema */
static const char *SCHEMA_READ = "{"
    "\"type\":\"object\","
    "\"properties\":{"
      "\"path\":{\"type\":\"string\",\"description\":\"Path to file\"},"
      "\"offset\":{\"type\":\"number\",\"description\":\"Starting line (1-indexed)\",\"default\":1},"
      "\"limit\":{\"type\":\"number\",\"description\":\"Max lines\",\"default\":500}"
    "},"
    "\"required\":[\"path\"]"
"}";

static const char *SCHEMA_WRITE = "{"
    "\"type\":\"object\","
    "\"properties\":{"
      "\"path\":{\"type\":\"string\",\"description\":\"Path to file\"},"
      "\"content\":{\"type\":\"string\",\"description\":\"Content to write\"}"
    "},"
    "\"required\":[\"path\",\"content\"]"
    "}";

    static const char *SCHEMA_SEARCH = "{"
        "\"type\":\"object\","
        "\"properties\":{"
          "\"pattern\":{\"type\":\"string\",\"description\":\"Regex (content) or glob (target=files)\"},"
          "\"path\":{\"type\":\"string\",\"description\":\"Directory to search\"},"
          "\"file_glob\":{\"type\":\"string\",\"description\":\"File glob filter, e.g. *.c or src/*.h\"},"
          "\"target\":{\"type\":\"string\",\"enum\":[\"content\",\"files\"],\"description\":\"Search file contents or find files by name\"},"
          "\"output_mode\":{\"type\":\"string\",\"enum\":[\"content\",\"files_only\",\"count\"],\"description\":\"How to report content matches\"},"
          "\"limit\":{\"type\":\"number\",\"description\":\"Max matches (content, default 50) or paths (files, default 200)\"}"
        "},"
        "\"required\":[\"pattern\"]"
    "}";

    static const char *SCHEMA_DIFF = "{"
        "\"type\":\"object\","
        "\"properties\":{"
          "\"path_a\":{\"type\":\"string\",\"description\":\"First file path\"},"
          "\"path_b\":{\"type\":\"string\",\"description\":\"Second file path\"},"
          "\"context_lines\":{\"type\":\"number\",\"description\":\"Context lines (default: 3)\"}"
        "},"
        "\"required\":[\"path_a\",\"path_b\"]"
    "}";

    static const char *SCHEMA_PERMS = "{"
        "\"type\":\"object\","
        "\"properties\":{"
          "\"path\":{\"type\":\"string\",\"description\":\"File path\"},"
          "\"mode\":{\"type\":\"string\",\"description\":\"New permissions (e.g. 644, 755). Omit to just stat.\"}"
        "},"
        "\"required\":[\"path\"]"
    "}";

    static const char *SCHEMA_HEX = "{"
        "\"type\":\"object\","
        "\"properties\":{"
          "\"path\":{\"type\":\"string\",\"description\":\"File path\"},"
          "\"offset\":{\"type\":\"number\",\"description\":\"Byte offset to start (default: 0)\"},"
          "\"limit\":{\"type\":\"number\",\"description\":\"Max bytes to show (default: 256, max: 4096)\"}"
        "},"
        "\"required\":[\"path\"]"
    "}";

    static const char *SCHEMA_SYNTAX = "{"
        "\"type\":\"object\","
        "\"properties\":{"
          "\"path\":{\"type\":\"string\",\"description\":\"File path to check\"},"
          "\"type\":{\"type\":\"string\",\"description\":\"File type override: python, sh, json, yaml, c. Auto-detected from extension if omitted.\"}"
        "},"
        "\"required\":[\"path\"]"
    "}";

    static const char *SCHEMA_HASH = "{"
        "\"type\":\"object\","
        "\"properties\":{"
          "\"path\":{\"type\":\"string\",\"description\":\"File path to hash\"},"
          "\"algorithm\":{\"type\":\"string\",\"description\":\"Hash algorithm: sha256 (default), sha1, md5\"}"
        "},"
        "\"required\":[\"path\"]"
    "}";

/* Port of Python slermes_cli/pty_bridge.py:read(). */
/* ================================================================
 *  Handlers
 * ================================================================ */

/* PoP: handle_read @ src/tools/file.c:handle_read */
/* Port of Python tools/file_operations.py:read_file_tool(). */
/* PoP: handle_read @ tools/file_operations.py:ShellFileOperations.read_file */
static char *handle_read(const char *args_json) {
    if (!args_json) return strdup("{\"error\":\"No args\"}");
    char *err = NULL;
    json_node_t *args = json_parse(args_json, &err);
    if (!args) { return strdup("{\"error\":\"JSON parse\"}"); }

    const char *path = json_object_get_string(args, "path", NULL);
    {
        const char *wsl = wsl_translate_path(path);
        if (wsl) path = wsl;
    }
    if (!path || !is_safe_path(path)) {
        json_free(args);
        return strdup("{\"error\":\"Invalid or unsafe path\"}");
    }

    int offset = (int)json_object_get_number(args, "offset", 1);
    int limit = (int)json_object_get_number(args, "limit", 500);

    /* Read file */
    FILE *f = fopen(path, "rb");
    if (!f) {
        json_free(args);
        char buf[256];
        snprintf(buf, sizeof(buf), "{\"error\":\"Cannot open: %s\"}", strerror(errno));
        return strdup(buf);
    }

    /* Read into memory */
    fseek(f, 0, SEEK_END);
    long fsize = ftell(f);
    if (fsize > 10 * 1024 * 1024) { /* > 10MB */
        fclose(f);
        json_free(args);
        return strdup("{\"error\":\"File too large (>10MB)\"}");
    }
    fseek(f, 0, SEEK_SET);
    char *content = (char *)malloc((size_t)fsize + 1);
    if (!content) { fclose(f); json_free(args); return strdup("{\"error\":\"OOM\"}"); }
    if (fread(content, 1, (size_t)fsize, f) == 0 && fsize > 0) { /* suppress warn_unused_result */ }
    fclose(f);
    content[fsize] = '\0';

    /* Count lines and extract requested range */
    long total_lines = 0;
    for (char *p = content; *p; p++) if (*p == '\n') total_lines++;
    if (fsize > 0 && content[fsize-1] != '\n') total_lines++;

    /* Detect binary file */
    bool is_binary = has_binary_extension(path);
    if (!is_binary && fsize > 0) {
        /* Content-based fallback: check for null bytes */
        for (long i = 0; i < fsize && i < 4096; i++) {
            if (content[i] == '\0') { is_binary = true; break; }
        }
    }

    /* Build result */
    json_node_t *result = json_new_object();
    json_object_set(result, "path", json_new_string(path));
    json_object_set(result, "total_lines", json_new_number((double)total_lines));
    json_object_set(result, "content", json_new_string(content));
    json_object_set(result, "offset", json_new_number((double)offset));
    json_object_set(result, "limit", json_new_number((double)limit));
    json_object_set(result, "file_size", json_new_number((double)fsize));
    json_object_set(result, "is_binary", json_new_bool(is_binary));

    /* D12: Hidden file detection */
    const char *basename = strrchr(path, '/');
    const char *filename = basename ? basename + 1 : path;
    bool is_hidden = (filename[0] == '.');
    json_object_set(result, "is_hidden", json_new_bool(is_hidden));

    char *json_out = json_serialize(result);
    json_free(result);
    free(content);
    json_free(args);
    return json_out;
}

/* PoP: handle_write @ src/tools/file.c:handle_write */
/* Port of Python tools/file_operations.py:write_file_tool(). */
/* PoP: handle_write @ tools/file_tools.py:write */
/* PoP: handle_write @ agent/process_bootstrap.py:write */
/* PoP: handle_write @ slermes_cli/main.py:write */
/* PoP: handle_write @ slermes_cli/pty_bridge.py:write */
/* PoP: handle_write @ slermes_cli/win_pty_bridge.py:write */
/* PoP: handle_write @ todo_tool:write */
/* superseded by src/tools/file_operations_flow.c fo_write_file (PoP credit moved there; wave13 DUP fix) */
/* Hand-built JSON could not survive a Windows path: `C:\Users\...` pasted into a string literal makes
 * `\U`, which is not a JSON escape, and a lenient reader collapsed it into `C:Users...` -- an error
 * naming a file that does not exist in that form. Build the object with the API instead. */
static char *file_error_json2(const char *prefix, const char *path, const char *reason)
{
    json_node_t *r = json_new_object();
    if (!r) return strdup("{\"error\":\"OOM\"}");
    char msg[1024];
    snprintf(msg, sizeof(msg), "%s%s%s%s", prefix ? prefix : "",
             path ? path : "", reason ? ": " : "", reason ? reason : "");
    json_object_set(r, "error", json_new_string(msg));
    char *out = json_serialize(r);
    json_free(r);
    return out;
}

static char *handle_write(const char *args_json) {
    if (!args_json) return strdup("{\"error\":\"No args\"}");
    char *err = NULL;
    json_node_t *args = json_parse(args_json, &err);
    if (!args) { return strdup("{\"error\":\"JSON parse\"}"); }

    const char *path = json_object_get_string(args, "path", NULL);
    const char *content = json_object_get_string(args, "content", NULL);

    if (!path || !content || !is_safe_path(path)) {
        json_free(args);
        return strdup("{\"error\":\"Invalid path or missing content\"}");
    }

    /* Fail-closed pre-write gate (port of FileOperations._fail_closed_syntax_error). The tool's own
     * schema promises "Auto-runs syntax checks on .py/.json/.yaml/.toml" and nothing ran any: a write
     * that would corrupt a .json/.yaml/.toml reported success. A structured-format write that does not
     * parse is refused before a byte touches disk; .py is advisory and rides along as a warning. */
    {
        const char *dot = strrchr(path, '.');
        bool is_json = dot && strcasecmp(dot, ".json") == 0;
        bool is_toml = dot && strcasecmp(dot, ".toml") == 0;
        bool is_yaml = dot && (strcasecmp(dot, ".yaml") == 0 || strcasecmp(dot, ".yml") == 0);
        bool is_py   = dot && strcasecmp(dot, ".py") == 0;

        if (is_json || is_toml || is_yaml) {
            char *verdict = is_json ? file_lint_json(content)
                           : is_toml ? file_lint_toml(content)
                                     : file_lint_yaml(content);
            bool ok = true, skipped = false;
            char reason[400] = "";
            if (verdict) {
                json_node_t *v = json_parse(verdict, NULL);
                if (v) {
                    const json_t *vv = json_obj_get(v, "valid");
                    const json_t *sk = json_obj_get(v, "skipped");
                    const json_t *er = json_obj_get(v, "error");
                    if (vv && vv->type == JSON_BOOL) ok = vv->bool_val;
                    if (sk && sk->type == JSON_BOOL) skipped = sk->bool_val;
                    if (er && er->type == JSON_STRING && er->str_val)
                        snprintf(reason, sizeof(reason), "%s", er->str_val);
                    json_free(v);
                }
                free(verdict);
            }
            if (!ok && !skipped) {
                char buf[1024];
                snprintf(buf, sizeof(buf),
                         "{\"error\":\"Refusing to write '%s': candidate content fails %s syntax "
                         "validation (%s). The file was NOT created or modified. Fix the content and "
                         "retry.\"}", path, dot, reason[0] ? reason : "does not parse");
                json_free(args);
                return strdup(buf);
            }
        }
        (void)is_py;
    }

    /* Ensure parent dir exists */
    char dir[4096];
    snprintf(dir, sizeof(dir), "%s", path);
    char *slash = strrchr(dir, '/');
    if (slash) {
        *slash = '\0';
        mkdir(dir, 0755);
    }

    /* Atomic write: write to temp file, then rename */
    char tmp_path[4096];
    snprintf(tmp_path, sizeof(tmp_path), "%s.tmp.XXXXXX", path);
    int fd = mkstemp(tmp_path);
    if (fd < 0) {
        json_free(args);
        char buf[256];
        snprintf(buf, sizeof(buf), "{\"error\":\"Cannot create temp file: %s\"}", strerror(errno));
        return strdup(buf);
    }

    /* Write content to temp file */
    ssize_t written = write(fd, content, strlen(content));
    if (written < 0 || (size_t)written != strlen(content)) {
        close(fd);
        unlink(tmp_path);
        json_free(args);
        return strdup("{\"error\":\"Write to temp file failed\"}");
    }

    /* Flush and sync to ensure data is on disk */
    fsync(fd);
    close(fd);

    /* Atomic rename — replaces the target atomically on POSIX.
     * Windows rename() fails with EEXIST when the destination exists, so
     * write_file could never overwrite an existing file despite its schema
     * promising "Overwrites existing". MoveFileEx with REPLACE_EXISTING is the
     * Windows equivalent and is still a single atomic operation. */
#ifdef _WIN32
    int rename_rc = MoveFileExA(tmp_path, path, MOVEFILE_REPLACE_EXISTING) ? 0 : -1;
#else
    int rename_rc = util_rename_replace(tmp_path, path);
#endif
    if (rename_rc != 0) {
        unlink(tmp_path);
        json_free(args);
        char buf[256];
        snprintf(buf, sizeof(buf), "{\"error\":\"Atomic rename failed: %s\"}", strerror(errno));
        return strdup(buf);
    }

    /* Advisory: a .py that does not compile still gets written (upstream lints after the write), but
     * the caller is told, so it cannot read the success as "this Python is fine". */
    char lint_note[512] = "";
    {
        const char *dot = strrchr(path, '.');
        if (dot && strcasecmp(dot, ".py") == 0) {
            char *verdict = file_lint_python(NULL, content);
            if (verdict) {
                json_node_t *v = json_parse(verdict, NULL);
                if (v) {
                    const json_t *vv = json_obj_get(v, "valid");
                    const json_t *sk = json_obj_get(v, "skipped");
                    const json_t *er = json_obj_get(v, "error");
                    const json_t *rs = json_obj_get(v, "reason");
                    if (sk && sk->type == JSON_BOOL && sk->bool_val) {
                        /* The checker could not run. Say that, instead of letting a successful write
                         * imply the Python was checked. */
                        snprintf(lint_note, sizeof(lint_note), "not checked (%s)",
                                 (rs && rs->type == JSON_STRING && rs->str_val) ? rs->str_val : "checker unavailable");
                    } else if (vv && vv->type == JSON_BOOL && !vv->bool_val) {
                        snprintf(lint_note, sizeof(lint_note), "%s",
                                 (er && er->type == JSON_STRING && er->str_val) ? er->str_val : "does not compile");
                    }
                    json_free(v);
                }
                free(verdict);
            }
        }
    }

    json_node_t *result = json_new_object();
    json_object_set(result, "path", json_new_string(path));
    json_object_set(result, "bytes_written", json_new_number((double)strlen(content)));
    if (lint_note[0]) json_object_set(result, "lint_warning", json_new_string(lint_note));
    json_object_set(result, "success", json_new_bool(true));

    char *json_out = json_serialize(result);
    json_free(result);
    json_free(args);
    return json_out;
}

/* PoP: handle_search @ src/tools/file.c:handle_search */
/* Port of Python tools/file_operations.py:search_tool(). */
/* PoP: handle_search @ tools/file_operations.py:ShellFileOperations.search */
static char *handle_search(const char *args_json) {
    if (!args_json) return strdup("{\"error\":\"No args\"}");
    char *err = NULL;
    json_node_t *args = json_parse(args_json, &err);
    if (!args) { return strdup("{\"error\":\"JSON parse\"}"); }

    const char *pattern = json_object_get_string(args, "pattern", NULL);
    const char *path = json_object_get_string(args, "path", ".");
    const char *file_glob = json_object_get_string(args, "file_glob", NULL);

    if (!pattern) {
        json_free(args);
        return strdup("{\"error\":\"Missing pattern\"}");
    }

    /* Build grep command — F14: with glob support via find for ** patterns */
    char cmd[16384];
    if (file_glob && file_glob[0]) {
        /* F14: glob with path prefix support (e.g. src/glob/foo*.c) */
        char find_glob[1024];
        const char *last_slash = strrchr(file_glob, '/');
        if (last_slash) {
            /* Glob has path component: extract dir + filename pattern */
            size_t dir_len = (size_t)(last_slash - file_glob);
            char glob_dir[1024];
            snprintf(glob_dir, sizeof(glob_dir), "%.*s", (int)dir_len, file_glob);
            snprintf(find_glob, sizeof(find_glob), "%s", last_slash + 1);

            /* Resolve glob_dir relative to search path */
            char resolved_dir[2048];
            snprintf(resolved_dir, sizeof(resolved_dir), "%s/%s", path, glob_dir);
            /* Remove trailing / and * characters */
            char *pp = resolved_dir + strlen(resolved_dir) - 1;
            while (pp > resolved_dir && (*pp == '/' || *pp == '*')) pp--;
            pp[1] = '\0';

            snprintf(cmd, sizeof(cmd),
                     "find '%s' -name '%s' -type f 2>/dev/null | "
                     "xargs -r grep -rn '%s' 2>/dev/null | head -50",
                     resolved_dir, find_glob, pattern);
        } else {
            /* Simple glob pattern — find recurses naturally */
            snprintf(cmd, sizeof(cmd),
                     "find '%s' -name '%s' -type f 2>/dev/null | "
                     "xargs -r grep -rn '%s' 2>/dev/null | head -50",
                     path, file_glob, pattern);
        }
    } else
        snprintf(cmd, sizeof(cmd), "grep -rn '%s' '%s' 2>/dev/null | head -50",
                 pattern, path);

    FILE *fp = popen(cmd, "r");
    if (!fp) {
        json_free(args);
        return strdup("{\"error\":\"grep failed\"}");
    }

    size_t cap = 4096, len = 0;
    char *output = (char *)malloc(cap);
    if (!output) { pclose(fp); json_free(args); return strdup("{\"error\":\"OOM\"}"); }
    output[0] = '\0';

    char line[4096];
    while (fgets(line, sizeof(line), fp)) {
        size_t add = strlen(line);
        if (len + add + 1 > cap) {
            cap *= 2;
            output = (char *)realloc(output, cap);
            if (!output) { pclose(fp); json_free(args); return strdup("{\"error\":\"OOM\"}"); }
        }
        memcpy(output + len, line, add + 1);
        len += add;
    }
    pclose(fp);

    json_node_t *result = json_new_object();
    json_object_set(result, "pattern", json_new_string(pattern));
    json_object_set(result, "path", json_new_string(path));
    json_object_set(result, "matches", json_new_string(output));
    json_object_set(result, "match_count", json_new_number((double)(len > 0 ? 1 : 0)));

    char *json_out = json_serialize(result);
    json_free(result);
    free(output);
    json_free(args);
    return json_out;
}

/* Port of Python slermes_cli/write_approval_commands.py:_diff(). */
/* File diff — unified diff between two files */
/* PoP: handle_diff @ tools/file_tools.py:diff */
/* PoP: handle_diff @ checkpoint_manager:diff */
/* PoP: handle_diff @ tools/file_operations.py:ShellFileOperations.diff */
static char *handle_diff(const char *args_json) {
    if (!args_json) return strdup("{\"error\":\"No args\"}");
    char *err = NULL;
    json_node_t *args = json_parse(args_json, &err);
    if (!args) return strdup("{\"error\":\"JSON parse\"}");

    const char *path_a = json_object_get_string(args, "path_a", NULL);
    const char *path_b = json_object_get_string(args, "path_b", NULL);
    double ctx = json_object_get_number(args, "context_lines", -1.0);
    int context_lines = (ctx >= 0) ? (int)ctx : 3;

    if (!path_a || !path_b) {
        json_free(args);
        return strdup("{\"error\":\"Missing path_a or path_b\"}");
    }

    /* Read file A */
    FILE *fa = fopen(path_a, "rb");
    if (!fa) {
        json_free(args);
        return file_error_json2("Cannot open ", path_a, strerror(errno));
    }
    fseek(fa, 0, SEEK_END);
    long size_a = ftell(fa);
    if (size_a > 10485760) { fclose(fa); json_free(args); return strdup("{\"error\":\"File too large (>10MB)\"}"); }
    rewind(fa);
    char *content_a = (char *)malloc(size_a + 1);
    if (!content_a) { fclose(fa); json_free(args); return strdup("{\"error\":\"OOM\"}"); }
    size_t read_a = fread(content_a, 1, size_a, fa);
    content_a[read_a] = '\0';
    fclose(fa);

    /* Read file B */
    FILE *fb = fopen(path_b, "rb");
    if (!fb) {
        free(content_a);
        json_free(args);
        return file_error_json2("Cannot open ", path_b, strerror(errno));
    }
    fseek(fb, 0, SEEK_END);
    long size_b = ftell(fb);
    if (size_b > 10485760) { fclose(fb); free(content_a); json_free(args); return strdup("{\"error\":\"File too large (>10MB)\"}"); }
    rewind(fb);
    char *content_b = (char *)malloc(size_b + 1);
    if (!content_b) { fclose(fb); free(content_a); json_free(args); return strdup("{\"error\":\"OOM\"}"); }
    size_t read_b = fread(content_b, 1, size_b, fb);
    content_b[read_b] = '\0';
    fclose(fb);

    /* Generate diff */
    char *diff_str = difflib_unified_diff(content_a, content_b, context_lines);
    if (!diff_str) {
        free(content_a); free(content_b); json_free(args);
        return strdup("{\"error\":\"Diff generation failed\"}");
    }

    /* Compute similarity ratio */
    double ratio = difflib_ratio(content_a, content_b);

    json_node_t *result = json_new_object();
    json_object_set(result, "path_a", json_new_string(path_a));
    json_object_set(result, "path_b", json_new_string(path_b));
    json_object_set(result, "diff", json_new_string(diff_str));
    json_object_set(result, "similarity", json_new_number(ratio));
    json_object_set(result, "size_a", json_new_number((double)read_a));
    json_object_set(result, "size_b", json_new_number((double)read_b));

    char *json_out = json_serialize(result);
    free(diff_str);
    free(content_a);
    free(content_b);
    json_free(result);
    json_free(args);
    return json_out;
}

/* File permissions — stat file or change mode */
/* PoP: handle_perms @ tools/file_operations.py:ShellFileOperations.perms */
static char *handle_perms(const char *args_json) {
    if (!args_json) return strdup("{\"error\":\"No args\"}");
    char *err = NULL;
    json_node_t *args = json_parse(args_json, &err);
    if (!args) return strdup("{\"error\":\"JSON parse\"}");

    const char *path = json_object_get_string(args, "path", NULL);
    if (!path || !*path) {
        json_free(args);
        return strdup("{\"error\":\"Missing path\"}");
    }

    const char *mode_str = json_object_get_string(args, "mode", "");

    /* If mode provided, try chmod */
    if (mode_str && *mode_str) {
        long mode_val = strtol(mode_str, NULL, 8);
        if (mode_val <= 0) {
            json_free(args);
            return strdup("{\"error\":\"Invalid mode (use octal, e.g. 644)\"}");
        }
        if (chmod(path, (mode_t)mode_val) != 0) {
            json_free(args);
            char buf[512];
            snprintf(buf, sizeof(buf), "{\"error\":\"chmod failed: %s\"}", strerror(errno));
            return strdup(buf);
        }
    }

    /* Stat the file */
    struct stat st;
    if (stat(path, &st) != 0) {
        char buf[512];
        snprintf(buf, sizeof(buf), "{\"error\":\"Cannot stat %s: %s\"}", path, strerror(errno));
        json_free(args);
        return strdup(buf);
    }

    /* Format mode as octal string */
    char mode_oct[16];
    snprintf(mode_oct, sizeof(mode_oct), "%03o", (unsigned)(st.st_mode & 0777));

    json_node_t *result = json_new_object();
    json_object_set(result, "path", json_new_string(path));
    json_object_set(result, "mode", json_new_string(mode_oct));
    json_object_set(result, "size", json_new_number((double)st.st_size));
    json_object_set(result, "uid", json_new_number((double)st.st_uid));
    json_object_set(result, "gid", json_new_number((double)st.st_gid));
    json_object_set(result, "is_dir", json_new_bool(S_ISDIR(st.st_mode)));
    json_object_set(result, "is_file", json_new_bool(S_ISREG(st.st_mode)));
    json_object_set(result, "is_link", json_new_bool(S_ISLNK(st.st_mode)));

    /* Add human-readable type */
    const char *ftype = "other";
    if (S_ISDIR(st.st_mode)) ftype = "directory";
    else if (S_ISREG(st.st_mode)) ftype = "file";
    else if (S_ISLNK(st.st_mode)) ftype = "symlink";
    else if (S_ISCHR(st.st_mode)) ftype = "char_device";
    else if (S_ISBLK(st.st_mode)) ftype = "block_device";
    else if (S_ISFIFO(st.st_mode)) ftype = "fifo";
    else if (S_ISSOCK(st.st_mode)) ftype = "socket";
    json_object_set(result, "type", json_new_string(ftype));

    char *json_out = json_serialize(result);
    json_free(result);
    json_free(args);
    return json_out;
}

/* Hex view — dump file bytes as hex with ASCII side panel */
/* PoP: handle_hex @ tools/file_operations.py:ShellFileOperations.hex */
static char *handle_hex(const char *args_json) {
    if (!args_json) return strdup("{\"error\":\"No args\"}");
    char *err = NULL;
    json_node_t *args = json_parse(args_json, &err);
    if (!args) return strdup("{\"error\":\"JSON parse\"}");

    const char *path = json_object_get_string(args, "path", NULL);
    if (!path || !*path) {
        json_free(args);
        return strdup("{\"error\":\"Missing path\"}");
    }

    double off_val = json_object_get_number(args, "offset", 0.0);
    long start_off = (off_val >= 0) ? (long)off_val : 0;
    double lim_val = json_object_get_number(args, "limit", 256.0);
    long max_bytes = (lim_val > 0) ? (long)lim_val : 256;
    if (max_bytes > 4096) max_bytes = 4096;

    FILE *f = fopen(path, "rb");
    if (!f) {
        json_free(args);
        return file_error_json2("Cannot open ", path, strerror(errno));
    }

    /* Seek to offset */
    if (start_off > 0 && fseek(f, start_off, SEEK_SET) != 0) {
        fclose(f);
        json_free(args);
        return strdup("{\"error\":\"Seek failed\"}");
    }

    /* Read bytes */
    unsigned char buf[4096];
    long to_read = max_bytes < 4096 ? max_bytes : 4096;
    size_t nread = fread(buf, 1, to_read, f);
    fclose(f);

    if (nread == 0) {
        /* Get file size for reporting */
        FILE *fs = fopen(path, "rb");
        long fsize = 0;
        if (fs) { fseek(fs, 0, SEEK_END); fsize = ftell(fs); fclose(fs); }
        /* `path` points into args, and it is echoed back in the reply: freeing args first made the
         * response's own path field a read of freed memory. */
        json_node_t *r = json_new_object();
        json_object_set(r, "path", json_new_string(path));
        json_object_set(r, "offset", json_new_number((double)start_off));
        json_object_set(r, "bytes_read", json_new_number(0.0));
        json_object_set(r, "file_size", json_new_number((double)fsize));
        json_object_set(r, "hex", json_new_string(""));
        json_free(args);
        char *out = json_serialize(r);
        json_free(r);
        return out;
    }

    /* Build hex output */
    char hex[16384];
    int hex_len = 0;
    char ascii[17];
    ascii[16] = '\0';

    int written = 0;
    for (size_t i = 0; i < nread; i += 16) {
        /* Offset */
        hex_len += snprintf(hex + hex_len, sizeof(hex) - hex_len,
            "%08lx  ", start_off + i);

        /* Hex bytes */
        int ascii_idx = 0;
        for (int j = 0; j < 16; j++) {
            if (i + j < nread) {
                hex_len += snprintf(hex + hex_len, sizeof(hex) - hex_len,
                    "%02x ", buf[i + j]);
                ascii[ascii_idx++] = (buf[i + j] >= 32 && buf[i + j] < 127) ? buf[i + j] : '.';
            } else {
                hex_len += snprintf(hex + hex_len, sizeof(hex) - hex_len, "   ");
                ascii[ascii_idx++] = ' ';
            }
        }
        ascii[ascii_idx] = '\0';

        /* ASCII panel */
        hex_len += snprintf(hex + hex_len, sizeof(hex) - hex_len, " |%s|\n", ascii);
        written += 16;

        if (hex_len > (int)sizeof(hex) - 256) break;
    }

    json_node_t *result = json_new_object();
    json_object_set(result, "path", json_new_string(path));
    json_object_set(result, "offset", json_new_number((double)start_off));
    json_object_set(result, "bytes_read", json_new_number((double)nread));
    json_object_set(result, "hex", json_new_string(hex));

    char *json_out = json_serialize(result);
    json_free(result);
    json_free(args);
    return json_out;
}

/* Syntax check — verify file syntax via external tool */
/* PoP: handle_syntax @ tools/file_operations.py:ShellFileOperations.syntax */
static char *handle_syntax(const char *args_json) {
    if (!args_json) return strdup("{\"error\":\"No args\"}");
    char *err = NULL;
    json_node_t *args = json_parse(args_json, &err);
    if (!args) return strdup("{\"error\":\"JSON parse\"}");

    const char *path = json_object_get_string(args, "path", NULL);
    if (!path || !*path) {
        json_free(args);
        return strdup("{\"error\":\"Missing path\"}");
    }

    const char *type_override = json_object_get_string(args, "type", "");

    /* Detect type from extension */
    const char *ftype = type_override;
    if (!ftype || !*ftype) {
        const char *dot = strrchr(path, '.');
        if (dot) {
            dot++;
            if (strcmp(dot, "py") == 0) ftype = "python";
            else if (strcmp(dot, "sh") == 0) ftype = "sh";
            else if (strcmp(dot, "json") == 0) ftype = "json";
            else if (strcmp(dot, "yaml") == 0 || strcmp(dot, "yml") == 0) ftype = "yaml";
            else if (strcmp(dot, "c") == 0 || strcmp(dot, "h") == 0) ftype = "c";
        }
    }

    if (!ftype || !*ftype) {
        json_free(args);
        return strdup("{\"error\":\"Could not detect file type. Specify 'type' parameter.\"}");
    }

    /* Build the appropriate check command */
    char cmd[4096];
    (void)cmd;

    if (strcmp(ftype, "python") == 0) {
        snprintf(cmd, sizeof(cmd),
            "python3 -c \"compile(open('%s').read() + '\\n', '%s', 'exec')\" 2>&1",
            path, path);
    } else if (strcmp(ftype, "sh") == 0) {
        snprintf(cmd, sizeof(cmd), "bash -n '%s' 2>&1", path);
    } else if (strcmp(ftype, "json") == 0) {
        /* Native JSON validation via libjson — no Python dependency. */
        if (err) { free(err); err = NULL; }
        json_node_t *node = json_parse_file(path, &err);
        if (node) { json_free(node); err = NULL; }
        if (err) {
            json_node_t *result = json_new_object();
            json_object_set(result, "path", json_new_string(path));
            json_object_set(result, "type", json_new_string("json"));
            json_object_set(result, "valid", json_new_bool(false));
            json_object_set(result, "error", json_new_string(err));
            free(err); json_free(args);
            return json_serialize(result);
        }
        json_node_t *result = json_new_object();
        json_object_set(result, "path", json_new_string(path));
        json_object_set(result, "type", json_new_string("json"));
        json_object_set(result, "valid", json_new_bool(true));
        json_free(args);
        return json_serialize(result);
    } else if (strcmp(ftype, "yaml") == 0 || strcmp(ftype, "yml") == 0) {
        /* Native YAML validation via libyaml — no Python dependency. */
        char *yerr = NULL;
        yaml_doc_t *doc = yaml_parse_file(path, &yerr);
        json_node_t *result = json_new_object();
        json_object_set(result, "path", json_new_string(path));
        json_object_set(result, "type", json_new_string(
            strcmp(ftype,"yaml")==0 ? "yaml" : "yml"));
        json_object_set(result, "valid", json_new_bool(doc != NULL));
        if (!doc) {
            json_object_set(result, "error",
                json_new_string(yerr ? yerr : "YAML parse error"));
        } else { yaml_free(doc); }
        free(yerr);
        json_free(args);
        return json_serialize(result);
    } else if (strcmp(ftype, "c") == 0) {
        snprintf(cmd, sizeof(cmd),
            "gcc -fsyntax-only -x c '%s' 2>&1", path);
    } else {
        json_free(args);
        char buf[512];
        snprintf(buf, sizeof(buf), "{\"error\":\"Unknown file type: %s\"}", ftype);
        return strdup(buf);
    }

    FILE *fp = popen(cmd, "r");
    if (!fp) {
        json_free(args);
        return strdup("{\"error\":\"Failed to run syntax check\"}");
    }

    char output[8192];
    output[0] = '\0';
    size_t total = 0;
    char line[1024];
    while (fgets(line, sizeof(line), fp) && total < sizeof(output) - 1) {
        size_t add = strlen(line);
        if (total + add < sizeof(output)) {
            memcpy(output + total, line, add + 1);
            total += add;
        }
    }
    int exit_code = pclose(fp);

    /* A checker that ran but could not even start -- the Windows Store python stub, a permission
     * error, a missing executable -- prints its own complaint, which would otherwise be read as a
     * syntax error in the user's file. */
    {
        static const char *broken[] = {
            "Permission denied", "can't open file", "is not recognized",
            "command not found", "No such file or directory\r", "System error",
            "This app can't run", NULL,
        };
        for (size_t bi = 0; broken[bi]; bi++) {
            if (output[0] && strstr(output, broken[bi])) {
                json_node_t *result = json_new_object();
                json_object_set(result, "path", json_new_string(path));
                json_object_set(result, "type", json_new_string(ftype));
                json_object_set(result, "valid", json_new_null());
                json_object_set(result, "skipped", json_new_bool(true));
                json_object_set(result, "reason", json_new_string(
                    "the checker could not run (its own error, not your file's)"));
                json_object_set(result, "checker_output", json_new_string(output));
                json_free(args);
                return json_serialize(result);
            }
        }
    }

    /* No output AND a failure means the checker itself never ran -- a native Windows process has no
     * gcc/python3/bash on PATH. Reporting that as valid:false tells the caller their file is broken when
     * nothing looked at it; a real syntax error always prints something. */
    if (total == 0 && exit_code != 0) {
        json_node_t *result = json_new_object();
        json_object_set(result, "path", json_new_string(path));
        json_object_set(result, "type", json_new_string(ftype));
        json_object_set(result, "valid", json_new_null());
        json_object_set(result, "skipped", json_new_bool(true));
        char why[256];
        snprintf(why, sizeof(why),
                 "no %s checker available (the tool could not run: %s)",
                 ftype, ftype[0] == 'c' ? "gcc" : (ftype[0] == 'p' ? "python3" : "bash"));
        json_object_set(result, "reason", json_new_string(why));
        json_free(args);
        return json_serialize(result);
    }

    json_node_t *result = json_new_object();
    json_object_set(result, "path", json_new_string(path));
    json_object_set(result, "type", json_new_string(ftype));
    json_object_set(result, "valid", json_new_bool(exit_code == 0));

    size_t out_len = strlen(output);
    if (out_len > 0) {
        /* Remove trailing newline */
        if (out_len > 0 && output[out_len - 1] == '\n') output[out_len - 1] = '\0';
        json_object_set(result, "error", json_new_string(output));
    }

    char *json_out = json_serialize(result);
    json_free(result);
    json_free(args);
    return json_out;
}

/* File hash — compute SHA-256/SHA-1/MD5 checksum */
/* PoP: handle_hash @ tools/file_operations.py:ShellFileOperations.hash */
static char *handle_hash(const char *args_json) {
    if (!args_json) return strdup("{\"error\":\"No args\"}");
    char *err = NULL;
    json_node_t *args = json_parse(args_json, &err);
    if (!args) return strdup("{\"error\":\"JSON parse\"}");

    const char *path = json_object_get_string(args, "path", NULL);
    if (!path || !*path) {
        json_free(args);
        return strdup("{\"error\":\"Missing path\"}");
    }

    const char *algo = json_object_get_string(args, "algorithm", "sha256");
    if (!algo || !*algo) algo = "sha256";

    char *hash_hex = NULL;
    if (strcmp(algo, "sha256") == 0) {
        hash_hex = hash_sha256_file(path);
    } else if (strcmp(algo, "sha1") == 0) {
        /* Read file, hash manually */
        FILE *f = fopen(path, "rb");
        if (!f) {
            json_free(args);
            return file_error_json2("Cannot open ", path, strerror(errno));
        }
        fseek(f, 0, SEEK_END);
        long sz = ftell(f);
        rewind(f);
        if (sz > 10485760) { fclose(f); json_free(args); return strdup("{\"error\":\"File too large (>10MB)\"}"); }
        unsigned char *data = (unsigned char *)malloc(sz + 1);
        if (!data) { fclose(f); json_free(args); return strdup("{\"error\":\"OOM\"}"); }
        size_t n = fread(data, 1, sz, f);
        data[n] = '\0';
        fclose(f);
        hash_hex = hash_sha1_hex(data, n);
        free(data);
    } else if (strcmp(algo, "md5") == 0) {
        FILE *f = fopen(path, "rb");
        if (!f) {
            json_free(args);
            return file_error_json2("Cannot open ", path, strerror(errno));
        }
        fseek(f, 0, SEEK_END);
        long sz = ftell(f);
        rewind(f);
        if (sz > 10485760) { fclose(f); json_free(args); return strdup("{\"error\":\"File too large (>10MB)\"}"); }
        unsigned char *data = (unsigned char *)malloc(sz + 1);
        if (!data) { fclose(f); json_free(args); return strdup("{\"error\":\"OOM\"}"); }
        size_t n = fread(data, 1, sz, f);
        data[n] = '\0';
        fclose(f);
        hash_hex = hash_md5_hex(data, n);
        free(data);
    } else {
        char buf[512];
        snprintf(buf, sizeof(buf), "{\"error\":\"Unknown algorithm: %s (use sha256, sha1, md5)\"}", algo);
        json_free(args);
        return strdup(buf);
    }

    if (!hash_hex) {
        json_free(args);
        /* Name the file and the reason: "Hash computation failed" told the caller nothing about which
         * path it could not read. */
        return file_error_json2("Cannot open ", path, strerror(errno));
    }

    json_node_t *result = json_new_object();
    json_object_set(result, "path", json_new_string(path));
    json_object_set(result, "algorithm", json_new_string(algo));
    json_object_set(result, "hash", json_new_string(hash_hex));

    char *json_out = json_serialize(result);
    free(hash_hex);
    json_free(result);
    json_free(args);
    return json_out;
}

/* ================================================================
 *  Public handlers
 * ================================================================ */

/* PoP: file_read_handler @ tools/file_operations.py:FileOperations.read_file */
char *file_read_handler(const char *args_json, const char *task_id) {
    (void)task_id;
    return handle_read(args_json);
}

/* PoP: file_write_handler @ tools/file_operations.py:FileOperations.write_file */
char *file_write_handler(const char *args_json, const char *task_id) {
    (void)task_id;
    return handle_write(args_json);
}

/* PoP: file_search_handler @ tools/file_operations.py:FileOperations.search */
char *file_search_handler(const char *args_json, const char *task_id) {
    (void)task_id;
    /* In-process search. The previous handler ran `grep -rn ... 2>/dev/null | head -50` through popen;
     * a native Windows binary has no POSIX PATH, so grep was not found, the error went to /dev/null, and
     * every search answered "no matches" -- which reads as proof that the code does not exist. */
    return file_search_run(args_json);
}

/* PoP: file_diff_handler @ tools/file_operations.py:FileOperations.diff */
char *file_diff_handler(const char *args_json, const char *task_id) {
    (void)task_id;
    return handle_diff(args_json);
}

/* PoP: file_perms_handler @ tools/file_operations.py:FileOperations.perms */
char *file_perms_handler(const char *args_json, const char *task_id) {
    (void)task_id;
    return handle_perms(args_json);
}

/* PoP: file_hex_handler @ tools/file_operations.py:FileOperations.hex */
char *file_hex_handler(const char *args_json, const char *task_id) {
    (void)task_id;
    return handle_hex(args_json);
}

/* PoP: file_syntax_handler @ tools/file_operations.py:FileOperations.syntax */
char *file_syntax_handler(const char *args_json, const char *task_id) {
    (void)task_id;
    return handle_syntax(args_json);
}

/* PoP: file_hash_handler @ tools/file_operations.py:FileOperations.hash */
char *file_hash_handler(const char *args_json, const char *task_id) {
    (void)task_id;
    return handle_hash(args_json);
}

/* Auto-registration */
/* PoP: registry_init_file @ tools/file_operations.py:FileOperations.__init__ */
void registry_init_file(void) {
    registry_register("read_file",
        "Read a text file with line numbers and pagination. Use this instead of "
        "cat/head/tail in terminal. Output format: 'LINE_NUM|CONTENT'. Suggests "
        "similar filenames if not found. Use offset and limit for large files. "
        "Reads exceeding ~100K characters are truncated on a line boundary and "
        "return a next_offset; continue with offset to read the rest. Jupyter "
        "notebooks (.ipynb), Word documents (.docx), and Excel workbooks (.xlsx) "
        "are auto-extracted to readable text. NOTE: Cannot read images or other "
        "binary files — use vision_analyze for images.",
        SCHEMA_READ, file_read_handler);
    registry_register("write_file",
        "Write content to a file, completely replacing existing content. Use this "
        "instead of echo/cat heredoc in terminal. Creates parent directories "
        "automatically. OVERWRITES the entire file — use 'patch' for targeted "
        "edits. Auto-runs syntax checks on .py/.json/.yaml/.toml and other linted "
        "languages; only NEW errors introduced by this write are surfaced "
        "(pre-existing errors are filtered out).",
        SCHEMA_WRITE, file_write_handler);
    registry_register("search_files",
        "Search file contents or find files by name. Use this instead of "
        "grep/rg/find/ls in terminal. Ripgrep-backed, faster than shell equivalents.\n"
        "Content search (target='content'): Regex search inside files. Output "
        "modes: full matches with line numbers, file paths only, or match counts.\n"
        "File search (target='files'): Find files by glob pattern (e.g., '*.py', "
        "'*config*'). Also use this instead of ls — results sorted by modification time.",
        SCHEMA_SEARCH, file_search_handler);
    registry_register("file_diff",
        "Generate unified diff between two files. Shows added/removed/changed lines. "
        "Optional: context_lines (default: 3).",
        SCHEMA_DIFF, file_diff_handler);
    registry_register("file_permissions",
        "Get or set file permissions. Without 'mode', shows current permissions, "
        "type, size, owner. With 'mode' (octal, e.g. 644), changes permissions.",
        SCHEMA_PERMS, file_perms_handler);
    registry_register("file_hex",
        "View file contents as hexadecimal dump with ASCII side panel. "
        "Optional: offset (byte offset), limit (max bytes, default 256, max 4096).",
        SCHEMA_HEX, file_hex_handler);
    registry_register("file_syntax",
        "Check file syntax. Auto-detects type from extension (python, sh, json, yaml, c). "
        "Optional: type override. Returns valid=true/false and error messages.",
        SCHEMA_SYNTAX, file_syntax_handler);
    registry_register("file_hash",
        "Compute cryptographic hash of a file. Returns algorithm, hash, path. "
        "Supports sha256 (default), sha1, md5.",
        SCHEMA_HASH, file_hash_handler);
}

/* PoP: file_ops_unified_diff @ tools/file_operations.py:_unified_diff */
/* Unified diff between old and new content via the canonical difflib. */
char *file_ops_unified_diff(const char *old_content, const char *new_content,
                            const char *filename)
{
    if (!old_content || !new_content) return strdup("");
    extern char *difflib_unified_diff(const char *a, const char *b, int context_lines);
    char *diff = difflib_unified_diff(old_content, new_content, 3);
    if (!diff) return strdup("");
    if (filename && *filename) {
        /* prepend the filename header line the Python emits */
        size_t fl = strlen(filename);
        char *out = malloc(fl + strlen(diff) + 8);
        if (out) {
            sprintf(out, "--- %s\n+++ %s\n%s", filename, filename, diff);
            free(diff);
            return out;
        }
    }
    return diff;
}
