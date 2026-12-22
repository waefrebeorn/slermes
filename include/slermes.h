/**
 * @defgroup slermes Main API
 * @brief Umbrella header for WuBu Slermes C implementation.
 *
 * This is a PURE RE-INCLUDE UMBRELLA — it contains NO protocol declarations
 * of its own. Every public symbol now lives in its focused subsystem header
 * (slermes_agent.h, slermes_cli.h, approval.h, slermes_cdp.h, slermes_vault.h,
 * slermes_audit.h, slermes_rate_limit.h, slermes_url_safety.h, slermes_redact.h,
 * slermes_sanitize.h, slermes_result_storage.h, slermes_config_setup.h,
 * slermes_delegate.h, slermes_provider_xai.h, slermes_gateway.h, ...).
 *
 * Translation units should include the focused header they actually need
 * instead of this umbrella (god-header elimination). This file exists only
 * for legacy/repo-wide consumers that want everything in one include.
 *
 * @{

 Historically this was a 1700+ line god header. It has been decomposed:
   - core types + constants  -> slermes_core_types.h (no circular includes)
   - agent/message/session   -> slermes_agent.h
   - CLI commands + cli_main -> slermes_cli.h
   - approval/clarify/cache  -> approval.h
   - browser CDP url config  -> slermes_cdp.h (-> src/tools/browser_tool_cdp.h)
   - redaction/sanitize      -> slermes_redact.h / slermes_sanitize.h
   - url blocklist/allowlist -> slermes_url_safety.h
   - credential vault        -> slermes_vault.h
   - audit log               -> slermes_audit.h
   - rate limiting           -> slermes_rate_limit.h
   - tool result storage     -> slermes_result_storage.h
   - config setup helpers    -> slermes_config_setup.h
   - delegate spawn pause    -> slermes_delegate.h
   - xAI model retirement    -> slermes_provider_xai.h
 * @}
 */

#ifndef SLERMES_H
#define SLERMES_H

/* Core types first (no circular includes). */
#include "slermes_core_types.h"

/* Dependency wrapper + subsystem headers (each self-contained). */
#include "slermes_json.h"
#include "slermes_yaml.h"
#include "slermes_http.h"
#include "slermes_crypto.h"
#include "slermes_db.h"
#include "slermes_display.h"
#include "slermes_skin.h"
#include "slermes_agent.h"
#include "slermes_credits_tracker.h"
#include "slermes_plugin.h"
#include "slermes_memory.h"
#include "slermes_tirith.h"
#include "slermes_media_cache.h"
#include "slermes_cli.h"
#include "slermes_cron.h"
#include "slermes_skills.h"

/* Focused subsystem protocol headers (the symbols that used to live here). */
#include "approval.h"
#include "slermes_cdp.h"
#include "slermes_redact.h"
#include "slermes_sanitize.h"
#include "slermes_url_safety.h"
#include "slermes_vault.h"
#include "slermes_audit.h"
#include "slermes_rate_limit.h"
#include "slermes_result_storage.h"
#include "slermes_config_setup.h"
#include "slermes_delegate.h"
#include "slermes_provider_xai.h"
#include "slermes_gateway.h"

/* Registry accessors — declared in registry.h. */
#include "registry.h"

#endif /* SLERMES_H */
