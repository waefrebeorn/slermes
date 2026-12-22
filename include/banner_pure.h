/* banner_pure.h — Port of slermes_cli/banner.py pure helpers.
 * Deterministic string/URL/format functions (no git, no subprocess, no TTY).
 */
#ifndef SLERMES_BANNER_PURE_H
#define SLERMES_BANNER_PURE_H

#include <stdbool.h>
#include <stddef.h>
#include "slermes_json.h"

#ifdef __cplusplus
extern "C" {
#endif


/* PoP: _format_context_length @ slermes_cli/banner.py:_format_context_length */
/* Format a token count: 128000 -> "128K", 1048576 -> "1M". Caller frees. */
char *banner_format_context_length(long long tokens);

/* PoP: _display_toolset_name @ slermes_cli/banner.py:_display_toolset_name */
/* Normalize internal toolset ids: strip trailing "_tools". Caller frees. */
char *banner_display_toolset_name(const char *toolset_name);

/* ── Git/update/snapshot surface (banner.py) ──────────────────────── */
bool banner_is_full_sha(const char *value);
void banner_snapshot_fingerprint(char *out_fp, size_t out_sz);
void banner_save_snapshot(const char *tools_json, const char *enabled_toolsets_json,
                          const char *availability_json, const char *toolset_map_json,
                          const char *skills_by_category_json);
void banner_compute_git_banner_state(char *out_json, size_t out_sz);
char *banner_resolve_repo_dir(void);
char *banner_git_short_hash(const char *repo_dir, const char *rev);

/* PoP: build_info_get_build_sha @ slermes_cli/build_info.py:get_build_sha */
char *build_info_get_build_sha(int short_len);
/* PoP: build_info_get_code_identity @ slermes_cli/build_info.py:get_code_identity */
json_t *build_info_get_code_identity(bool refresh);

int  banner_check_for_updates(void);
void banner_prefetch_update_check(void);
int  banner_get_update_result(double timeout_seconds);
void banner_compute_toolset_availability(const char *enable_toolsets_json,
                                         char *out_json, size_t out_sz);

#ifdef __cplusplus
}
#endif

#endif /* SLERMES_BANNER_PURE_H */
