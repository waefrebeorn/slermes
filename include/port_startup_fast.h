/*
 * port_startup_fast.h — C11 port of pure helpers from
 * slermes_cli/_startup_fast.py.
 *
 * Ports deterministic, I/O-free helpers from the fast startup path.
 */

#ifndef PORT_STARTUP_FAST_H
#define PORT_STARTUP_FAST_H

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* PoP: is_termux_env @ slermes_cli/_startup_fast.py:is_termux_env */
/* True when the process appears to be running inside Termux. */
bool sf_is_termux_env(void);

/* PoP: is_termux_fast_version_argv @ slermes_cli/_startup_fast.py:is_termux_fast_version_argv */
/* True when argv matches Termux's fast version list: --version/-V/version. */
bool sf_is_termux_fast_version_argv(int argc, char **argv);

/* PoP: is_global_fast_version_argv @ slermes_cli/_startup_fast.py:is_global_fast_version_argv */
/* True when argv matches the global fast version list: --version/-V. */
bool sf_is_global_fast_version_argv(int argc, char **argv);

/* PoP: is_container_startup_environment @ slermes_cli/_startup_fast.py:is_container_startup_environment */
/* True when INSIDE a container (fast path then safe). */
bool sf_is_container_startup_environment(void);

/* PoP: active_profile_may_override_home @ slermes_cli/_startup_fast.py:active_profile_may_override_home */
/* Does an active non-default profile redirect SLERMES_HOME? */
bool sf_active_profile_may_override_home(const char *slermes_root);

/* PoP: container_mode_may_be_active @ slermes_cli/_startup_fast.py:container_mode_may_be_active */
/* Conservative probe for NixOS container-mode routing. */
bool sf_container_mode_may_be_active(void);

/* PoP: read_openai_version @ slermes_cli/_startup_fast.py:read_openai_version */
/* Read OpenAI SDK version from sys.path without importlib.metadata. */
char *sf_read_openai_version(void);

/* PoP: read_install_method @ slermes_cli/_startup_fast.py:read_install_method */
/* Read the .install_method stamp file, if present. */
char *sf_read_install_method(void);

/* PoP: _resolved_home @ slermes_cli/_startup_fast.py:_resolved_home */
/* Resolve SLERMES_HOME: $SLERMES_HOME or ~/.slermes. */
char *sf_resolved_home(void);

/* PoP: project_root_str @ slermes_cli/_startup_fast.py:project_root_str */
/* The project root (repo dir) as a string. */
char *sf_project_root_str(void);

/* PoP: ensure_project_root_on_path @ slermes_cli/_startup_fast.py:ensure_project_root_on_path */
/* Put the project root at sys.path[0], deduping realpath-equivalents. */
void sf_ensure_project_root_on_path(void);

/* PoP: print_fast_version_info @ slermes_cli/_startup_fast.py:print_fast_version_info */
/* Print version info to stdout before the heavy import wall. */
void sf_print_fast_version_info(const char *version, const char *release_date);

/* PoP: try_fast_version @ slermes_cli/_startup_fast.py:try_fast_version */
/* Handle --version/-V before the heavy import wall. Returns true if handled. */
bool sf_try_fast_version(int argc, char **argv);

#ifdef __cplusplus
}
#endif

#endif /* PORT_STARTUP_FAST_H */
