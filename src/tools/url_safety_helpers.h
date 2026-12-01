#ifndef TOOLS_URL_SAFETY_HELPERS_H
#define TOOLS_URL_SAFETY_HELPERS_H
#include <stdbool.h>
/* One prototype. This file used to declare tools_url_safety_allows_private_ip_resolution() with the arguments the
 * other way round from both the definition (url_safety_helpers.c:19) and the public header
 * (include/url_safety_helpers.h:14), which both use (hostname, scheme). The types match either way, so a caller
 * including THIS header compiled clean and passed the host as the scheme -- and the function returns false for any
 * scheme that is not "https", so every such call answered false. A predicate failing closed is still a wrong answer.
 */
#include "url_safety_helpers.h"
#endif
