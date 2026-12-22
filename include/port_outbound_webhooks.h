/*
 * port_outbound_webhooks.h — pure delivery-shape helpers from
 * agent/outbound_webhooks.py. The profile/timestamp reads and the queue/
 * worker IO stay unported: these take those facts as parameters.
 */
#ifndef PORT_OUTBOUND_WEBHOOKS_H
#define PORT_OUTBOUND_WEBHOOKS_H

/* _serialize_payload: build the POST body JSON:
 * {"hook_event_name","profile", ...extra, "delivery_id","timestamp"}.
 * extra_json is the _payload_fields(kwargs) object (may be NULL/empty obj).
 * Returns malloc'd JSON string (the encoded body); caller frees. */
char *owp_serialize_payload(const char *event, const char *profile,
                           const char *delivery_id, const char *timestamp,
                           const char *extra_json);

/* _build_delivery: the delivery dict "url","label","event","body","headers",
 * "timeout". Headers always carry Content-Type/User-Agent/X-Slermes-Event/
 * X-Slermes-Delivery; a non-empty secret adds X-Slermes-Signature-256 =
 * "sha256=<hex HMAC-SHA256(secret, body)>". Returns malloc'd JSON, caller frees. */
char *owp_build_delivery_json(const char *event, const char *url,
                             const char *label, const char *secret, int timeout,
                             const char *body, const char *delivery_id);

/* _parse_single_target: validate one hooks.outbound entry (raw_json object)
 * against the valid-events and tool-scoped-events sets and a resolved
 * env secret. Returns a malloc'd JSON object
 * {"url","events":[...],"name","secret"?, "matcher"?, "timeout"} or NULL when
 * the entry is rejected. Caller frees. */
char *owp_parse_single_target(const char *raw_json, const char *valid_hooks_json,
                             const char *tool_scoped_json, const char *env_secret,
                             int default_timeout);

#endif /* PORT_OUTBOUND_WEBHOOKS_H */
