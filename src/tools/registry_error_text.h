/* registry_bound_error_text -- shared port of tools/registry.py:_bound_error_text.
 * Lives in its own translation unit so the water-cup gate links exactly this code instead of the whole
 * util_helpers.c (whose other functions drag in the registry, MOA and standalone-send symbols).
 */
#ifndef SLERMES_REGISTRY_ERROR_TEXT_H
#define SLERMES_REGISTRY_ERROR_TEXT_H

char *registry_bound_error_text(const char *text);

#endif
