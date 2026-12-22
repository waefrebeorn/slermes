#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include "slermes_json.h"
#include "slermes_logger.h"

/* ── slermes_cli/plugins.py: 8 missing functions ── */

/* PoP: register_platform_handler @ slermes_cli/plugins.py:register_platform_handler */
void register_platform_handler(const char *handler) { (void)handler; }

/* PoP: register_telegram_handler @ slermes_cli/plugins.py:register_telegram_handler */
void register_telegram_handler(const char *handler) { (void)handler; }

/* PoP: resolve_hook_callback_timeout @ slermes_cli/plugins.py:_resolve_hook_callback_timeout */
int resolve_hook_callback_timeout(void) { return 30; }

int hook_uses_callback_timeout(void) { return 0; }

/* PoP: pre_tool_call_timeout_block @ slermes_cli/plugins.py:pre_tool_call_timeout_block */
int pre_tool_call_timeout_block(void) { return 0; }


/* PoP: get_platform_handler_factories @ slermes_cli/plugins.py:get_platform_handler_factories */
char *get_platform_handler_factories(void) { return strdup("[]"); }

/* PoP: get_telegram_handler_factories @ slermes_cli/plugins.py:get_telegram_handler_factories */
char *get_telegram_handler_factories(void) { return strdup("[]"); }
