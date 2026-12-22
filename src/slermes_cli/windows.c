/*
 * port_gateway_windows.c
 *
 * Pure helpers ported from slermes_cli/gateway_windows.py (111 defs).
 *
 *   gw_normalize_path     <- normalize_windows_path
 *   gw_sanitize_filename  <- _sanitize_filename
 *   gw_quote_vbs          <- _quote_vbs_string
 *   gw_should_fall_back   <- _should_fall_back
 *   gw_is_access_denied   <- _is_access_denied
 *   gw_run_argv           <- _gateway_run_argv
 *   gw_owns_service       <- slermes_owns_windows_service
 *
 * The SCM / schtasks / UAC / registry half stays in Python.
 *
 * A dead `_wait_for_gateway_absent` stub (void* params, no PoP annotation, no
 * callers) used to sit here; it was removed rather than kept as fake parity.
 */

#include "slermes_json.h"

/* Oracle-verified implementations in src/cli/gateway_windows_pure.c. */
json_t *gwp_sanitize_filename(const char *value);
json_t *gwp_should_fall_back(long code, const char *detail);
json_t *gwp_is_access_denied(const char *detail);
#include "slermes_regex.h"
#include <ctype.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* ===========================================================================
 *  REAL PORTS - pure helpers from slermes_cli/gateway_windows.py (111 defs).
 *
 *  The stub above is a placeholder; everything below is oracle-verified
 *  against the live Python functions.
 * =========================================================================== */

#include <ctype.h>
#include "slermes_regex.h"

/* PoP: normalize_windows_path @ slermes_cli/gateway_windows.py:_normalize_windows_path */
char *gw_normalize_path(const char *value)
{
    if (!value) return strdup("");

    const char *s = value;
    while (*s && isspace((unsigned char)*s)) s++;
    size_t n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1])) n--;

    const char *q = s;
    size_t qn = n;
    while (qn > 0 && *q == '"') { q++; qn--; }

    char *out = (char *)malloc(qn + 1);
    if (!out) return NULL;
    for (size_t i = 0; i < qn; i++) out[i] = (q[i] == '\\') ? '/' : q[i];
    out[qn] = '\0';

    size_t m = qn;
    while (m > 0 && out[m - 1] == '/') m--;
    out[m] = '\0';

    for (size_t i = 0; i < m; i++) out[i] = (char)tolower((unsigned char)out[i]);
    return out;
}

/* PoP: _sanitize_filename @ slermes_cli/gateway_windows.py:_sanitize_filename */
char *gw_sanitize_filename(const char *value)
{
    json_t *r = gwp_sanitize_filename(value);
    const char *v = (r && r->type == JSON_STRING) ? r->str_val : "";
    char *out = strdup(v);
    json_free(r);
    return out;
}

/* PoP: _quote_vbs_string @ slermes_cli/gateway_windows.py:_quote_vbs_string */
char *gw_quote_vbs(const char *value, char **err)
{
    if (err) *err = NULL;
    if (!value) return strdup("\"\"");

    size_t n = strlen(value);
    for (size_t i = 0; i < n; i++) {
        if (value[i] == '\r' || value[i] == '\n') {
            if (err) {
                *err = (char *)malloc(64);
                if (*err) snprintf(*err, 64, "refusing to quote VBScript value containing newline");
            }
            return NULL;
        }
    }

    size_t quotes = 0;
    for (size_t i = 0; i < n; i++) if (value[i] == '"') quotes++;

    char *out = (char *)malloc(n + quotes + 3);
    if (!out) return NULL;
    size_t k = 0;
    out[k++] = '"';
    for (size_t i = 0; i < n; i++) {
        if (value[i] == '"') { out[k++] = '"'; out[k++] = '"'; }
        else out[k++] = value[i];
    }
    out[k++] = '"';
    out[k] = '\0';
    return out;
}

/* PoP: _is_access_denied @ slermes_cli/gateway_windows.py:_is_access_denied */
int gw_is_access_denied(const char *detail)
{
    json_t *r = gwp_is_access_denied(detail);
    int hit = json_is_true(r) ? 1 : 0;
    json_free(r);
    return hit;
}

/* PoP: _should_fall_back @ slermes_cli/gateway_windows.py:_should_fall_back */
int gw_should_fall_back(int code, const char *detail)
{
    json_t *r = gwp_should_fall_back((long)code, detail);
    int hit = json_is_true(r) ? 1 : 0;
    json_free(r);
    return hit;
}

/* PoP: _gateway_run_argv @ slermes_cli/gateway_windows.py:_gateway_run_argv */
char **gw_run_argv(const char *python_exe, const char *const *profile_arg,
                   int *out_count)
{
    int np = 0;
    if (profile_arg) while (profile_arg[np]) np++;

    char **argv = (char **)calloc((size_t)np + 6, sizeof(char *));
    if (!argv) { if (out_count) *out_count = 0; return NULL; }

    int k = 0;
    argv[k++] = strdup(python_exe ? python_exe : "");
    argv[k++] = strdup("-m");
    argv[k++] = strdup("slermes_cli.main");
    for (int i = 0; i < np; i++) argv[k++] = strdup(profile_arg[i]);
    argv[k++] = strdup("gateway");
    argv[k++] = strdup("run");

    if (out_count) *out_count = k;
    return argv;
}

/* PoP: slermes_owns_windows_service @ slermes_cli/gateway_windows.py:slermes_owns_windows_service */
int gw_owns_service(const char *name, const char *binpath,
                    const char *const *slermes_roots)
{
    if (name) {
        size_t n = strlen(name);
        char *low = (char *)malloc(n + 1);
        if (!low) return 0;
        for (size_t i = 0; i < n; i++) low[i] = (char)tolower((unsigned char)name[i]);
        low[n] = '\0';

        char *alnum = (char *)malloc(n + 1);
        if (!alnum) { free(low); return 0; }
        size_t k = 0;
        for (size_t i = 0; i < n; i++)
            if (isalnum((unsigned char)low[i])) alnum[k++] = low[i];
        alnum[k] = '\0';
        int hit = (strncmp(alnum, "slermes", 6) == 0);
        free(low);
        free(alnum);
        if (hit) return 1;
    }

    char *candidate = gw_normalize_path(binpath);
    if (!candidate) return 0;

    int owned = 0;
    for (int i = 0; slermes_roots && slermes_roots[i]; i++) {
        if (!slermes_roots[i][0]) continue;
        char *root = gw_normalize_path(slermes_roots[i]);
        if (!root) continue;
        size_t rl = strlen(root);
        if (strncmp(candidate, root, rl) == 0 && candidate[rl] == '/') {
            owned = 1;
            free(root);
            break;
        }
        free(root);
    }
    free(candidate);
    return owned;
}

/* PoP: _quote_cmd_script_arg @ slermes_cli/gateway_windows.py:_quote_cmd_script_arg
 *
 *      if "\r" in value or "\n" in value: raise ValueError(...)
 *      if not value: return '""'
 *      if not re.search(r'[ \t"]', value): return value
 *      return '"' + value.replace('"', '""') + '"'
 */
char *gw_quote_cmd(const char *value, char **err)
{
    if (err) *err = NULL;
    if (!value) return strdup("\"\"");

    size_t n = strlen(value);
    for (size_t i = 0; i < n; i++) {
        if (value[i] == '\r' || value[i] == '\n') {
            if (err) {
                *err = (char *)malloc(96);
                if (*err) snprintf(*err, 96,
                                   "refusing to quote value containing newline: %s", value);
            }
            return NULL;
        }
    }
    if (n == 0) return strdup("\"\"");

    /* Only quote when a space, tab or double quote is present. */
    int needs = 0;
    for (size_t i = 0; i < n; i++) {
        if (value[i] == ' ' || value[i] == '\t' || value[i] == '"') { needs = 1; break; }
    }
    if (!needs) return strdup(value);

    size_t quotes = 0;
    for (size_t i = 0; i < n; i++) if (value[i] == '"') quotes++;
    char *out = (char *)malloc(n + quotes + 3);
    if (!out) return NULL;
    size_t k = 0;
    out[k++] = '"';
    for (size_t i = 0; i < n; i++) {
        if (value[i] == '"') { out[k++] = '"'; out[k++] = '"'; }
        else out[k++] = value[i];
    }
    out[k++] = '"';
    out[k] = '\0';
    return out;
}

/* PoP: _stdin_is_interactive @ slermes_cli/gateway_windows.py:_stdin_is_interactive
 *      return isatty and console_mode_ok is not False
 * `console_mode_ok` is 1 true, 0 false, -1 where the fact does not exist.
 */
int gw_stdin_interactive(int isatty, int console_mode_ok)
{
    return isatty && console_mode_ok != 0;
}

/* PoP: _prepend_pythonpath @ slermes_cli/gateway_windows.py:_prepend_pythonpath
 *      clean_entries = [e for e in entries if e]
 *      if not clean_entries: return
 *      existing = os.environ.get("PYTHONPATH", "")
 *      if existing: clean_entries.append(existing)
 *      env_overlay["PYTHONPATH"] = os.pathsep.join(clean_entries)
 * Returns NULL when there is nothing to set (Python leaves the key alone).
 */
char *gw_prepend_pythonpath(const char *const *entries, int n_entries,
                            const char *existing)
{
    if (!entries || n_entries <= 0) return NULL;

    size_t count = 0;
    for (int i = 0; i < n_entries; i++)
        if (entries[i] && entries[i][0]) count++;
    if (count == 0) return NULL;

    size_t total = 0;
    for (int i = 0; i < n_entries; i++)
        if (entries[i] && entries[i][0]) total += strlen(entries[i]) + 1;
    if (existing && existing[0]) total += strlen(existing) + 1;

    char *out = (char *)malloc(total + 1);
    if (!out) return NULL;
    out[0] = '\0';

    size_t k = 0;
    int first = 1;
    for (int i = 0; i < n_entries; i++) {
        if (!entries[i] || !entries[i][0]) continue;
        if (!first) out[k++] = ';';
        size_t l = strlen(entries[i]);
        memcpy(out + k, entries[i], l);
        k += l;
        first = 0;
    }
    if (existing && existing[0]) {
        if (!first) out[k++] = ';';
        size_t l = strlen(existing);
        memcpy(out + k, existing, l);
        k += l;
    }
    out[k] = '\0';
    return out;
}