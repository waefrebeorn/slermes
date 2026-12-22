/*
 * port_gateway_windows.h -- pure helpers ported from
 * slermes_cli/gateway_windows.py.
 *
 * The SCM / schtasks / UAC / registry half stays in Python.
 */
#ifndef PORT_GATEWAY_WINDOWS_H
#define PORT_GATEWAY_WINDOWS_H

#include <stddef.h>

/* normalize_windows_path -- strip, lstrip('"'), '\'->'/', rstrip('/'),
 * casefold. Caller frees. */
char *gw_normalize_path(const char *value);

/* _sanitize_filename -- replace the Windows-illegal set with '_'. Caller frees. */
char *gw_sanitize_filename(const char *value);

/* _quote_vbs_string -- a VBScript string literal (embedded quotes doubled).
 * Refuses a newline: returns NULL and sets *err. Caller frees both. */
char *gw_quote_vbs(const char *value, char **err);

/* _is_access_denied -- the 7-locale access-denied pattern. */
int gw_is_access_denied(const char *detail);

/* _should_fall_back -- exit 124, or a fallback-pattern match. */
int gw_should_fall_back(int code, const char *detail);

/* _gateway_run_argv -- python -m slermes_cli.main [profile...] gateway run.
 * `profile_arg` is a pre-split NULL-terminated list. Caller frees each string
 * and the array. */
char **gw_run_argv(const char *python_exe, const char *const *profile_arg,
                   int *out_count);

/* slermes_owns_windows_service -- a Slermes-named service, or one whose binary
 * sits under a Slermes root. */
int gw_owns_service(const char *name, const char *binpath,
                    const char *const *slermes_roots);

/* _quote_cmd_script_arg -- quote one argument inside a .cmd body. Refuses a
 * newline: returns NULL and sets *err. Caller frees both. */
char *gw_quote_cmd(const char *value, char **err);

/* _stdin_is_interactive -- isatty and console_mode_ok is not False.
 * console_mode_ok: 1 true, 0 false, -1 unknown (not Windows). */
int gw_stdin_interactive(int isatty, int console_mode_ok);

/* _prepend_pythonpath -- non-empty entries plus the existing PYTHONPATH,
 * joined with ';' (Windows os.pathsep). NULL when there is nothing to set. */
char *gw_prepend_pythonpath(const char *const *entries, int n_entries,
                            const char *existing);

#endif /* PORT_GATEWAY_WINDOWS_H */
