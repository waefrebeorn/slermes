/**
 * @file slermes_gateway_display_config.h
 * @brief Display config API (port of Python gateway/display_config.py).
 */
#ifndef SLERMES_GATEWAY_DISPLAY_CONFIG_H
#define SLERMES_GATEWAY_DISPLAY_CONFIG_H

#include "slermes_gateway_types.h"
#include "slermes_json.h"

/* ================================================================
 *  Display Config
 * ================================================================ */

/* Resolve a display setting with per-platform override support.
 * Resolution: platform override > global setting > default.
 * Returns malloc'd string or NULL. Caller must free. */
char *resolve_display_setting(json_node_t *user_config,
                               const char *platform_key,
                               const char *setting,
                               const char *fallback);

/* Normalize a display value string (lowercase).
 * Returns malloc'd string. Caller must free. */
char *normalise_display_value(const char *setting, const char *value);

#endif /* SLERMES_GATEWAY_DISPLAY_CONFIG_H */