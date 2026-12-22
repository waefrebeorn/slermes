/* apicp_content_has_visible_payload -- shared port of gateway/platforms/api_server.py
 * :_content_has_visible_payload. Declared here so the gate can call the same code the adapter calls; the
 * alternative was a static copy that no harness could reach, which is how this function sat behind a GAP sentinel
 * while a (wrong) implementation was already in the adapter.
 */
#ifndef SLERMES_CONTENT_PAYLOAD_H
#define SLERMES_CONTENT_PAYLOAD_H
#include <stdbool.h>

bool apicp_content_has_visible_payload(const char *content);

#endif
