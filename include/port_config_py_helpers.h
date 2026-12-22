/*
 * port_config_py_helpers.h — Faithful C11 ports of the remaining module-level
 * pure helpers from Python slermes_cli/config.py (the 40 REAL_GAP set scanned in
 * the parity battleground). Each C function carries the exact
 *   /* PoP: <cname> @ slermes_cli/config.py:<pyname> *\/
 * comment so the scanner credits it to the next matching definition.
 *
 * Split into two translation units:
 *   port_config_py_pure.c   — pure transforms, no filesystem/config-load I/O
 *   port_config_py_io.c     — helpers that read/write config.yaml / .env
 *
 * Reuses existing ports where possible:
 *   config_deep_merge            (port_config_pure.c  = _deep_merge)
 *   config_items_by_unique_name  (port_config_pure.c  = _items_by_unique_name)
 *   config_normalize_max_turns   (port_config_pure.c  = _normalize_max_turns_config)
 *   normalize_custom_provider_entry_json (port_config_helpers.c = _normalize_custom_provider_entry)
 *   coerce_ssl_verify / coerce_config_version / is_env_config_key /
 *   format_config_get_value / validate_config_key (port_config_helpers.c)
 */

#ifndef PORT_CONFIG_PY_HELPERS_H
#define PORT_CONFIG_PY_HELPERS_H

#include <stdbool.h>
#include <stddef.h>

#include "slermes_json.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---- reuse declarations from sibling ports ---- */
json_t *config_deep_merge(const json_t *base, const json_t *override);
json_t *config_items_by_unique_name(const json_t *items);
json_t *config_normalize_max_turns(const json_t *config_in);
char *normalize_custom_provider_entry_json(const char *entry_json, const char *provider_key);
int  coerce_ssl_verify(const char *value, int is_bool, int bool_val);
int  coerce_config_version(const char *value, int is_bool);
bool is_env_config_key(const char *key);
bool validate_config_key(const char *key, char *suggestion, size_t sug_size);
void format_config_get_value(const char *value, int as_json, char *out, size_t out_size);

/* ===================================================================
 * port_config_py_pure.c  (no filesystem I/O)
 * =================================================================== */

/* normalize_route_base_url — route-identity normalizer (slermes_cli/route_identity.py).
 * Lowercases scheme + host only; preserves path, trailing slash, query,
 * whitespace and bracketed host syntax verbatim. Returns malloc'd string. */
/* PoP: normalize_route_base_url @ slermes_cli/config.py:normalize_route_base_url */
char *config_normalize_route_base_url(const char *url);

/* _coerce_ssl_verify — wrapper exposing the config.py name. */
/* PoP: _coerce_ssl_verify @ slermes_cli/config.py:_coerce_ssl_verify */
int config_coerce_ssl_verify(const char *value);

/* _coerce_config_version — wrapper exposing the config.py name. */
/* PoP: _coerce_config_version @ slermes_cli/config.py:_coerce_config_version */
int config_coerce_config_version(const char *value);

/* _is_env_config_key — wrapper exposing the config.py name. */
/* PoP: _is_env_config_key @ slermes_cli/config.py:_is_env_config_key */
bool config_is_env_config_key(const char *key);

/* _format_config_get_value — wrapper exposing the config.py name. */
/* PoP: _format_config_get_value @ slermes_cli/config.py:_format_config_get_value */
void config_format_config_get_value(const char *value, int as_json, char *out, size_t out_size);

/* _suggest_closest_key — thin wrapper over validate_config_key. */
/* PoP: _suggest_closest_key @ slermes_cli/config.py:_suggest_closest_key */
bool config_suggest_closest_key(const char *key, char *suggestion, size_t sug_size);

/* _deep_merge — alias for the ported config_deep_merge. */
/* PoP: _deep_merge @ slermes_cli/config.py:_deep_merge */
json_t *config_py_deep_merge(const json_t *base, const json_t *override);

/* _items_by_unique_name — alias for the ported config_items_by_unique_name. */
/* PoP: _items_by_unique_name @ slermes_cli/config.py:_items_by_unique_name */
json_t *config_py_items_by_unique_name(const json_t *items);

/* _normalize_max_turns_config — alias for the ported config_normalize_max_turns. */
/* PoP: _normalize_max_turns_config @ slermes_cli/config.py:_normalize_max_turns_config */
json_t *config_py_normalize_max_turns(const json_t *config_in);

/* _get_nested — return dotted-path value from nested dict/list; NULL if missing. */
/* PoP: _get_nested @ slermes_cli/config.py:_get_nested */
json_t *config_py_get_nested(const json_t *config, const char *dotted_key);

/* _set_nested — set a dotted key path, creating dicts on demand. Returns 0 ok, <0 error. */
/* PoP: _set_nested @ slermes_cli/config.py:_set_nested */
int config_py_set_nested(json_t *config, const char *dotted_key, json_t *value);
/* save_config_value — faithful port of slermes_cli/config.py:save_config_value.
 * Loads merged config as JSON, sets a dotted key, persists atomically. */
int config_py_save_value(const char *dotted_key, json_t *value);
/* Public config.yaml path accessor (mirrors get_config_path()). */
void config_py_get_config_path(char *buf, size_t sz);

/* _unset_nested — remove a dotted key. Returns 1 if removed, 0 if absent. */
/* PoP: _unset_nested @ slermes_cli/config.py:_unset_nested */
int config_py_unset_nested(json_t *config, const char *dotted_key);

/* _explicit_config_paths — collect leaf dotted paths of a raw config. */
/* PoP: _explicit_config_paths @ slermes_cli/config.py:_explicit_config_paths */
char **config_py_explicit_paths(const json_t *config, int *out_count); /* caller frees array+strings */

/* _strip_default_values — drop keys equal to defaults; preserve_keys kept.
 * preserve is a JSON array of segment arrays (tuple paths). Returns a new json_t (caller frees). */
/* PoP: _strip_default_values @ slermes_cli/config.py:_strip_default_values */
json_t *config_py_strip_default_values(const json_t *config, const json_t *defaults,
                                        const json_t *preserve);

/* _normalize_root_model_keys — migrate stale root-level model keys into model:. */
/* PoP: _normalize_root_model_keys @ slermes_cli/config.py:_normalize_root_model_keys */
json_t *config_py_normalize_root_model_keys(const json_t *config_in);

/* _merge_partial_save — merge override over raw, deep-merging shared dicts. */
/* PoP: _merge_partial_save @ slermes_cli/config.py:_merge_partial_save */
json_t *config_py_merge_partial_save(const json_t *raw, const json_t *override);

/* _preserve_env_ref_templates — restore ${VAR} templates when value unchanged. */
/* PoP: _preserve_env_ref_templates @ slermes_cli/config.py:_preserve_env_ref_templates */
json_t *config_py_preserve_env_ref_templates(const json_t *current, const json_t *raw,
                                              const json_t *loaded_expanded);

/* _env_ref_var_name — normalize a ${...} body to its env var name, or NULL. */
/* PoP: _env_ref_var_name @ slermes_cli/config.py:_env_ref_var_name */
char *config_py_env_ref_var_name(const char *ref);

/* _env_ref_snapshot — map every ${VAR} name in obj to its current env value. */
/* PoP: _env_ref_snapshot @ slermes_cli/config.py:_env_ref_snapshot */
void config_py_env_ref_snapshot(const json_t *obj, json_t *snapshot); /* snapshot is an object */

/* _env_expand_match — expand one ${VAR}/${env:VAR} match body. Returns malloc'd. */
/* PoP: _env_expand_match @ slermes_cli/config.py:_env_expand_match */
char *config_py_env_expand_match(const char *inner); /* inner = text between ${ and } */

/* normalize_extra_headers — coerce a dict to {str:str}, dropping None values. */
/* PoP: normalize_extra_headers @ slermes_cli/config.py:normalize_extra_headers */
json_t *config_py_normalize_extra_headers(const json_t *extra_headers);

/* is_provider_enabled — whether a providers.<name> block is enabled. */
/* PoP: is_provider_enabled @ slermes_cli/config.py:is_provider_enabled */
bool config_py_is_provider_enabled(const json_t *provider_cfg);

/* _custom_provider_entry_to_provider_config — translate legacy entry to v12 shape. */
/* PoP: _custom_provider_entry_to_provider_config @ slermes_cli/config.py:_custom_provider_entry_to_provider_config */
json_t *config_py_custom_provider_entry_to_provider_config(const json_t *entry, const char *provider_key);

/* get_config_value — nested get with default (delegates to _get_nested). */
/* PoP: get_config_value @ slermes_cli/config.py:get_config_value */
json_t *config_py_get_config_value(const json_t *cfg, const char *dotted_key, const json_t *default_val);

/* unset_config_value — unset a dotted key (delegates to _unset_nested). */
/* PoP: unset_config_value @ slermes_cli/config.py:unset_config_value */
int config_py_unset_config_value(json_t *cfg, const char *dotted_key);

/* _resolve_slermes_uid_gid — parse SLERMES_UID/SLERMES_GID env (best-effort). */
/* PoP: _resolve_slermes_uid_gid @ slermes_cli/config.py:_resolve_slermes_uid_gid */
void config_py_resolve_slermes_uid_gid(long *out_uid, long *out_gid);
void config_py_chown_to_slermes_uid(const char *path);

/* _is_container — detect Docker/Podman/LXC container. */
/* PoP: _is_container @ slermes_cli/config.py:_is_container */
bool config_py_is_container(void);

/* _secure_dir — best-effort chmod 0700 (or SLERMES_HOME_MODE) + chown to slermes uid. */
/* PoP: _secure_dir @ slermes_cli/config.py:_secure_dir */
void config_py_secure_dir(const char *path);

/* _secure_file — best-effort chmod 0600. */
/* PoP: _secure_file @ slermes_cli/config.py:_secure_file */
void config_py_secure_file(const char *path);

/* _sanitize_env_lines — sanitize concatenated .env entries into clean lines.
 * Returns malloc'd normalized text. */
/* PoP: _sanitize_env_lines @ slermes_cli/config.py:_sanitize_env_lines */
char *config_py_sanitize_env_lines(const char *text);

/* ===================================================================
 * port_config_py_io.c  (filesystem / config-load I/O)
 * =================================================================== */

/* _ensure_default_soul_md — seed/upgrade SOUL.md in SLERMES_HOME. */
/* PoP: _ensure_default_soul_md @ slermes_cli/config.py:_ensure_default_soul_md */
void config_py_ensure_default_soul_md(const char *home);

/* _ensure_slermes_home_managed — managed-mode home verification + SOUL.md seed. */
/* PoP: _ensure_slermes_home_managed @ slermes_cli/config.py:_ensure_slermes_home_managed */
int config_py_ensure_slermes_home_managed(const char *home); /* 0 ok, <0 error */

/* _backup_corrupt_config — snapshot a broken config.yaml to .corrupt.<ts>.bak. */
/* PoP: _backup_corrupt_config @ slermes_cli/config.py:_backup_corrupt_config */
char *config_py_backup_corrupt_config(const char *config_path);

/* _warn_config_parse_failure — log + stderr a parse failure, snapshot backup. */
/* PoP: _warn_config_parse_failure @ slermes_cli/config.py:_warn_config_parse_failure */
void config_py_warn_config_parse_failure(const char *config_path, const char *exc_msg,
                                          int fallback_last_known_good);

/* _warn_once_per_provider — deduplicated warning. */
/* PoP: _warn_once_per_provider @ slermes_cli/config.py:_warn_once_per_provider */
void config_py_warn_once_per_provider(const char *provider_key, const char *signature,
                                       const char *msg);

/* atomic_config_write — require readable + atomic write of config.yaml. */
/* PoP: atomic_config_write @ slermes_cli/config.py:atomic_config_write */
int config_py_atomic_config_write(const char *config_path, const json_t *data);

/* require_readable_config_before_write — refuse to clobber unreadable config. */
/* PoP: require_readable_config_before_write @ slermes_cli/config.py:require_readable_config_before_write */
int config_py_require_readable_config_before_write(const char *config_path);

/* _persist_migration — persist a migrated config (delegates to save). */
/* PoP: _persist_migration @ slermes_cli/config.py:_persist_migration */
int config_py_persist_migration(const json_t *config);

/* Read raw config.yaml (no defaults merged). NULL if absent/empty. */
json_t *config_py_read_raw_config(void);

/* _load_config_impl — load + deep-merge + normalize + expand env refs. */
/* PoP: _load_config_impl @ slermes_cli/config.py:_load_config_impl */
json_t *config_py_load_config_impl(int want_deepcopy);

/* load_config_readonly — the read-only config accessor used by feature-flag
 * checkers (is_feature_on / *_enabled). Real thin wrapper over
 * _load_config_impl (readonly = no mutation, no write path). The Python side
 * reads the same merged config; this makes the dependent config-driven gaps
 * genuinely portable instead of NULL-stubbed.
 * PoP: load_config_readonly @ slermes_cli/config.py:load_config_readonly */
json_t *config_py_load_config_readonly(void);

/* _inject_profile_env_vars — inject profile env vars from config. */
/* PoP: _inject_profile_env_vars @ slermes_cli/config.py:_inject_profile_env_vars */
void config_py_inject_profile_env_vars(json_t *env, const json_t *config);

/* _inject_platform_plugin_env_vars — inject platform plugin env vars. */
/* PoP: _inject_platform_plugin_env_vars @ slermes_cli/config.py:_inject_platform_plugin_env_vars */
void config_py_inject_platform_plugin_env_vars(json_t *env, const json_t *config);

/* get_env_value_prefer_dotenv — read value preferring .env over config.yaml. */
/* PoP: get_env_value_prefer_dotenv @ slermes_cli/config.py:get_env_value_prefer_dotenv */
char *config_py_get_env_value_prefer_dotenv(const char *key);

/* write_platform_config_field — persist one platforms.<key>.<field>. */
/* PoP: write_platform_config_field @ slermes_cli/config.py:write_platform_config_field */
int config_py_write_platform_config_field(const char *platform_key, const char *field_key,
                                           const json_t *value, int raw);

/* get_compatible_custom_providers — unified custom-provider view. */
/* PoP: get_compatible_custom_providers @ slermes_cli/config.py:get_compatible_custom_providers */
json_t *config_py_get_compatible_custom_providers(const json_t *config);

/* get_custom_provider_tls_settings — TLS settings for a matching base_url. */
/* PoP: get_custom_provider_tls_settings @ slermes_cli/config.py:get_custom_provider_tls_settings */
json_t *config_py_get_custom_provider_tls_settings(const char *base_url, const json_t *custom_providers);

/* get_custom_provider_extra_headers — extra_headers for a matching base_url. */
/* PoP: get_custom_provider_extra_headers @ slermes_cli/config.py:get_custom_provider_extra_headers */
json_t *config_py_get_custom_provider_extra_headers(const char *base_url, const json_t *custom_providers);

/* apply_custom_provider_tls_to_client_kwargs — attach TLS knobs to kwargs. */
/* PoP: apply_custom_provider_tls_to_client_kwargs @ slermes_cli/config.py:apply_custom_provider_tls_to_client_kwargs */
void config_py_apply_custom_provider_tls_to_client_kwargs(json_t *client_kwargs, const char *base_url,
                                                           const json_t *custom_providers);

/* apply_custom_provider_extra_headers_to_client_kwargs — merge headers onto kwargs. */
/* PoP: apply_custom_provider_extra_headers_to_client_kwargs @ slermes_cli/config.py:apply_custom_provider_extra_headers_to_client_kwargs */
void config_py_apply_custom_provider_extra_headers_to_client_kwargs(json_t *client_kwargs, const char *base_url,
                                                                   const json_t *custom_providers);

/* recommended_update_command_for_method — update command for an install method. */
/* PoP: recommended_update_command_for_method @ slermes_cli/config.py:recommended_update_command_for_method */
void config_py_recommended_update_command_for_method(const char *method, char *out, size_t out_size);

/* ---- slermes_cli/config.py REAL_GAP closures (bare Python names) ---- */
/* PoP: is_nix_install_method @ slermes_cli/config.py:is_nix_install_method */
bool is_nix_install_method(const char *method);
/* PoP: get_custom_provider_model_capability @ slermes_cli/config.py:get_custom_provider_model_capability */
json_t *get_custom_provider_model_capability(const char *model, const char *base_url,
                                             const char *capability,
                                             const json_t *custom_providers);
/* PoP: split_model_config_default @ slermes_cli/config.py:split_model_config_default */
void split_model_config_default(const json_t *raw_default, char **out_model, char **out_provider);
/* PoP: resolve_turn_limit @ slermes_cli/config.py:resolve_turn_limit */
long long resolve_turn_limit(const json_t *raw, long long default_value);
/* PoP: render_personality_prompt @ slermes_cli/config.py:render_personality_prompt */
char *render_personality_prompt(const json_t *value);
/* PoP: terminal_config_owned_env_vars @ slermes_cli/config.py:terminal_config_owned_env_vars */
json_t *terminal_config_owned_env_vars(const json_t *terminal_config);
/* PoP: resolve_cron_model_drift_defaults @ slermes_cli/config.py:resolve_cron_model_drift_defaults */
void resolve_cron_model_drift_defaults(const json_t *config, char **out_provider, char **out_model);
/* PoP: cron_model_drift_axes @ slermes_cli/config.py:cron_model_drift_axes */
json_t *cron_model_drift_axes(const json_t *job, const char *current_provider,
                              const char *current_model, const json_t *config);
/* PoP: build_cron_model_impact @ slermes_cli/config.py:build_cron_model_impact */
json_t *build_cron_model_impact(const char *current_provider, const char *current_model,
                                const json_t *config, const json_t *jobs);

/* ===================================================================
 * config_py_pure.c — pure-gap closure batch (oracle_config_pure).
 * Live underscore-prefixed defs; ownership documented at each definition.
 * =================================================================== */
#include "port_config.h"        /* CFG_ENV_* codes, cfg_* helpers */
#include "port_config_nested.h" /* cfg_loc_t, cfg_greedy_literal_match */

/* _split_key_path — NEW JSON array of segments (caller frees); NULL key -> NULL. */
json_t *config_py_split_key_path(const char *key);
/* _greedy_literal_match — n_consumed > 0 + literal key in out, else 0 (None). */
int config_py_greedy_literal_match(const json_t *container, const json_t *parts,
                                   char *out, size_t cap);
/* _phantom_sibling — 1 + shadowing key in out, else 0 (None). */
int config_py_phantom_sibling(const json_t *container, const char *part, char *out, size_t cap);
/* _locate_nested — 1 + filled loc (caller frees key/parents/parent_keys), 0 None. */
int config_py_locate_nested(json_t *root, const json_t *parts, cfg_loc_t *loc);
/* _validate_entry_list / _validate_custom_providers / _validate_fallback_model —
 * append {severity,message,hint} issue objects to the borrowed issues array. */
void config_py_validate_entry_list(json_t *issues, const json_t *entries, const char *label,
                                   const json_t *fields, const char *severity,
                                   const char *message, const char *hint);
void config_py_validate_custom_providers(json_t *issues, const json_t *cp);
void config_py_validate_fallback_model(json_t *issues, const json_t *fb);
/* _strip_dotted_keys — mutates cfg in place; *out_stripped NEW sorted array. */
json_t *config_py_strip_dotted_keys(json_t *cfg, const json_t *dotted_keys, json_t **out_stripped);
/* _is_non_env_secret_ref / _is_secret_config_key / _looks_structured_value. */
bool config_py_is_non_env_secret_ref(const char *ref);
bool config_py_is_secret_config_key(const char *key);
bool config_py_looks_structured_value(const char *value);
/* _canonicalize_config — NEW config; NULL + *err_msg "Type: msg" on raise. */
json_t *config_py_canonicalize_config(const json_t *config, char **err_msg);
/* _ensure_dict — BORROWED child dict, replacing missing/non-dict with {}. */
json_t *config_py_ensure_dict(json_t *parent, const char *key);
/* _commented_sections_for_save — malloc'd text or NULL (None / AttributeError
 * via *err_msg). */
char *config_py_commented_sections_for_save(const json_t *normalized, char **err_msg);
/* _omitted_config_paths — NEW array of dotted paths in existing-key order. */
json_t *config_py_omitted_config_paths(const json_t *existing, const json_t *proposed);
/* _expected_container_type — static "mapping"/"list" or NULL (no I/O). */
const char *config_py_expected_container_type(const char *key, const json_t *user_config);
/* _refuse_container_type_mismatch — NEW value to store, or NULL + *err_msg
 * (exact _exit_invalid text; live sys.exit(1)s). */
json_t *config_py_refuse_container_type_mismatch(const char *key, const json_t *value,
                                                 const json_t *user_config, int force,
                                                 char **err_msg);
/* install-method shims (live constants False/False/""). */
bool config_py_is_uv_tool_install(void);
bool config_py_is_unsupported_install_method(const char *method);
char *config_py_format_unsupported_install_warning(const char *method); /* malloc'd "" */
/* _env_var_policy_name — is_windows: 1/0/-1 host default; writes into out. */
void config_py_env_var_policy_name(const char *key, int is_windows, char *out, size_t cap);
/* validate_env_var_name_for_write — CFG_ENV_* code; exact ValueError text in
 * err on failure. launch_denylist: borrowed JSON array of names (seam for the
 * live dynamic env_writer_launch_denylist() registry). */
int config_py_validate_env_var_name_for_write(const char *key, int is_windows,
                                              const json_t *launch_denylist,
                                              char *err, size_t errcap);
/* _install_method_stamp — pure core: caller passes utf-8-sig-decoded stamp
 * text (NULL for the OSError path); static supported method or NULL. */
const char *config_py_install_method_stamp(const char *text);

#ifdef __cplusplus
}
#endif

#endif /* PORT_CONFIG_PY_HELPERS_H */
