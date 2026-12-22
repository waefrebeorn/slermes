/*
 * port_agent_relay_llm.h — C11 port of agent/relay_llm.py.
 *
 * Provides Relay-managed LLM execution (execute / stream) plus the pure
 * helpers used to shape provider requests: _jsonable, _json_equal, _namespace,
 * _is_cancellation, _provider_request, _relay_request_body, _codec_round_trip,
 * _codec, _provider_request_body, _restore_provider_message_extensions,
 * _logical_parent, _complete_logical, _recover_successful_callback,
 * complete_logical_call, and the ManagedLlmStream / AnthropicStreamAccumulator
 * types.
 */
#ifndef PORT_AGENT_RELAY_LLM_H
#define PORT_AGENT_RELAY_LLM_H

#include <stdbool.h>
#include <stddef.h>
#include "port_agent_relay_runtime.h"
#include "slermes_json.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ── Pure helpers (no Relay dependency) ────────────────────────────────── */

/* PoP: _jsonable @ agent/relay_llm.py:_jsonable */
/* Returns a malloc'd json_t (caller frees with json_free). NULL input
 * yields a JSON null node. */
json_t *relay_llm_jsonable(const void *value);

/* PoP: _namespace @ agent/relay_llm.py:_namespace */
/* Returns a shallow namespace struct mirroring the json keys of `value`.
 * Caller frees via relay_llm_namespace_free. */
typedef struct {
    char  **keys;   /* N keys           */
    void  **vals;   /* N json_t* (owned) */
    size_t  count;
} relay_llm_namespace_t;

relay_llm_namespace_t *relay_llm_namespace(const json_t *value);
void relay_llm_namespace_free(relay_llm_namespace_t *ns);
const void *relay_llm_namespace_get(const relay_llm_namespace_t *ns, const char *key);
const char *relay_llm_namespace_get_str(const relay_llm_namespace_t *ns, const char *key, const char *def);

/* PoP: _json_equal @ agent/relay_llm.py:_json_equal */
bool relay_llm_json_equal(const void *left, const void *right);

/* PoP: _is_cancellation @ agent/relay_llm.py:_is_cancellation */
bool relay_llm_is_cancellation(const char *error_kind);

/* PoP: _has_running_event_loop @ agent/relay_llm.py:_has_running_event_loop */
bool relay_llm_has_running_event_loop(void);

/* PoP: _run_awaitable @ agent/relay_llm.py:_run_awaitable */
/* C has no awaitables; the value is returned unchanged (the runtime's
 * run_in_session_async already runs the operation off the caller's stack). */
void *relay_llm_run_awaitable(void *value);

/* ── Request-shaping helpers ──────────────────────────────────────────── */

/* PoP: _provider_request @ agent/relay_llm.py:_provider_request */
/* Rewrites a serialized provider request JSON by substituting next_request's
 * fields. Returns a malloc'd json_t (caller frees). */
json_t *relay_llm_provider_request(const json_t *original,
                                   const json_t *next_request,
                                   const json_t *relay_request_body,
                                   const json_t *codec_baseline_body,
                                   const json_t *metadata);

/* PoP: _relay_request_body @ agent/relay_llm.py:_relay_request_body */
json_t *relay_llm_relay_request_body(const json_t *request, const json_t *metadata);

/* PoP: _restore_provider_message_extensions @ agent/relay_llm.py:_restore_provider_message_extensions */
/* Restore provider wire fields (reasoning_content/reasoning_details) that
 * Relay's typed codec cannot represent. Mutates `final` in place; returns
 * `final` for chaining. */
json_t *relay_llm_restore_provider_message_extensions(const json_t *original,
                                                      json_t *final,
                                                      const json_t *baseline,
                                                      const json_t *intercepted);

/* PoP: _codec_round_trip_request_body @ agent/relay_llm.py:_codec_round_trip_request_body */
json_t *relay_llm_codec_round_trip_request_body(const json_t *backend_codec,
                                                const json_t *relay_request,
                                                const json_t *relay_request_body,
                                                const json_t *metadata);

/* PoP: _codec @ agent/relay_llm.py:_codec */
/* Returns the codec name string (e.g. "OpenAIChatCodec") or NULL. */
char *relay_llm_codec(const json_t *metadata);

/* PoP: _provider_request_body @ agent/relay_llm.py:_provider_request_body */
json_t *relay_llm_provider_request_body(const json_t *content, const json_t *metadata);

/* ── Logical-call management ────────────────────────────────────────────── */

/* PoP: _logical_parent @ agent/relay_llm.py:_logical_parent */
/* Returns true when a logical scope was found/created on `turn`.
 * Sets *out_turn, *out_handle and *out_request_id (request id malloc'd,
 * caller frees). */
bool relay_llm_logical_parent(relay_runtime_t *runtime,
                              relay_session_t *session,
                              relay_handle_t parent,
                              const json_t *metadata,
                              relay_turn_t **out_turn,
                              relay_handle_t *out_handle,
                              char **out_request_id);

/* PoP: _complete_logical @ agent/relay_llm.py:_complete_logical */
void relay_llm_complete_logical(relay_turn_t *turn,
                                relay_handle_t handle,
                                const char *request_id,
                                const char *outcome);

/* PoP: _recover_successful_callback @ agent/relay_llm.py:_recover_successful_callback */
bool relay_llm_recover_successful_callback(json_t **raw_response,
                                           const char *relay_error_kind,
                                           const char *relay_error_message,
                                           const char *callback_error_kind,
                                           const char *callback_error_message,
                                           relay_turn_t *logical_turn,
                                           relay_handle_t logical_handle,
                                           const char *logical_request_id,
                                           bool defer_logical_completion);

/* PoP: complete_logical_call @ agent/relay_llm.py:complete_logical_call */
void relay_llm_complete_logical_call(const char *api_request_id, const char *outcome);

/* ── Managed LLM execution (Relay path) ──────────────────────────────── */

/* Callback that the provider invokes to produce a raw (non-managed) response.
 * Returns a malloc'd json_t (the serialized provider response). */
typedef json_t *(*relay_llm_provider_callback)(void *user);

/* PoP: execute @ agent/relay_llm.py:execute */
/* Runs one non-streaming provider attempt.
 *   request_json   — serialised provider request (malloc'd, caller frees)
 *   callback       — provider callback
 *   cb_user        — opaque state passed to callback
 *   session_id     — execution session
 *   name           — provider/scope name
 *   model_name     — model identifier
 *   metadata_json  — optional metadata JSON object string (may be NULL)
 *   defer_logical_completion — if true, caller must complete the logical scope
 * Returns a malloc'd json_t (caller frees) or NULL on managed-execution failure. */
json_t *relay_llm_execute(const json_t *request_json,
                          relay_llm_provider_callback callback, void *cb_user,
                          const char *session_id,
                          const char *name, const char *model_name,
                          const char *metadata_json,
                          bool defer_logical_completion);

/* PoP: execute_async @ agent/relay_llm.py:execute_async */
/* C has no async; the runtime runs the operation on a worker thread and
 * joins, which is the faithful equivalent of awaiting inside the session. */
json_t *relay_llm_execute_async(const json_t *request_json,
                                relay_llm_provider_callback callback, void *cb_user,
                                const char *session_id,
                                const char *name, const char *model_name,
                                const char *metadata_json,
                                bool defer_logical_completion);

/* PoP: execute_current @ agent/relay_llm.py:execute_current */
/* Runs a provider attempt under the inherited Slermes turn when present. */
json_t *relay_llm_execute_current(const json_t *request_json,
                                  relay_llm_provider_callback callback, void *cb_user,
                                  const char *name, const char *model_name,
                                  const char *metadata_json,
                                  bool defer_logical_completion);

/* PoP: execute_current_async @ agent/relay_llm.py:execute_current_async */
json_t *relay_llm_execute_current_async(const json_t *request_json,
                                        relay_llm_provider_callback callback, void *cb_user,
                                        const char *name, const char *model_name,
                                        const char *metadata_json,
                                        bool defer_logical_completion);

/* ── ManagedLlmStream ──────────────────────────────────────────────────── */

typedef struct relay_llm_managed_stream relay_llm_managed_stream_t;
typedef struct anthropic_stream_accumulator anthropic_stream_accumulator_t;

/* PoP: stream_current @ agent/relay_llm.py:stream_current */
/* Runs a provider stream under the inherited Slermes turn when present, else
 * returns the raw factory result. When `completed_response_predicate` is set
 * and the factory returns a complete response instead of an iterator, the
 * completed response is returned directly (Python's unwrap). The managed
 * stream is returned when the factory produces a real stream. */
relay_llm_managed_stream_t *relay_llm_stream_current(
    const json_t *request_json,
    void *(*stream_factory)(void *user), void *sf_user,
    const char *name, const char *model_name,
    void (*finalizer)(void *user), void *fin_user,
    bool (*completed_response_predicate)(const json_t *raw_stream),
    const char *metadata_json,
    bool defer_logical_completion);

/* ── ManagedLlmStream ──────────────────────────────────────────────────── */

/* stream @ agent/relay_llm.py:stream — see the typedef above. */
relay_llm_managed_stream_t *relay_llm_stream(
    const json_t *request,
    void *(*stream_factory)(void *user), void *sf_user,
    const char *session_id, const char *name, const char *model_name,
    void (*finalizer)(void *user), void *fin_user,
    void (*on_stream_created)(void *user, void *raw_stream), void *osc_user,
    void (*on_chunk)(void *user, const json_t *chunk), void *oc_user,
                    void *(*chunk_adapter)(const json_t *chunk),
    bool (*accept_chunk)(const json_t *chunk),
    bool (*completed_response_predicate)(const json_t *raw_stream),
    const char *metadata_json,
    bool defer_logical_completion);

/* PoP: __init__ @ agent/relay_llm.py:ManagedLlmStream.__init__ */
relay_llm_managed_stream_t *relay_llm_managed_stream_new(
    const json_t *request,
    void *(*stream_factory)(void *user), void *sf_user,
    const char *session_id, const char *name, const char *model_name,
    void (*finalizer)(void *user), void *fin_user,
    void (*on_stream_created)(void *user, void *raw_stream), void *osc_user,
    void (*on_chunk)(void *user, const json_t *chunk), void *oc_user,
                    void *(*chunk_adapter)(const json_t *chunk),
    bool (*accept_chunk)(const json_t *chunk),
    bool (*completed_response_predicate)(const json_t *raw_stream),
    const char *metadata_json,
    bool defer_logical_completion);

/* PoP: __iter__ @ agent/relay_llm.py:ManagedLlmStream.__iter__ */
relay_llm_managed_stream_t *relay_llm_managed_stream_iter(relay_llm_managed_stream_t *s);

/* PoP: __next__ @ agent/relay_llm.py:ManagedLlmStream.__next__ */
/* Returns true + malloc'd json_t when a chunk is available, false on end. */
bool relay_llm_managed_stream_next(relay_llm_managed_stream_t *s, json_t **out_chunk);

/* PoP: close @ agent/relay_llm.py:ManagedLlmStream.close */
void relay_llm_managed_stream_close(relay_llm_managed_stream_t *s);

/* PoP: _close @ agent/relay_llm.py:ManagedLlmStream._close */
void relay_llm_managed_stream_shutdown(relay_llm_managed_stream_t *s,
                                       const char *logical_outcome);

/* PoP: _preserve_pending_provider_chunks @ agent/relay_llm.py:ManagedLlmStream._preserve_pending_provider_chunks */
void relay_llm_managed_stream_preserve_pending(relay_llm_managed_stream_t *s);

/* The completed response captured when the factory returned a full response
 * instead of an iterator (Python's `final_response`). NULL when streaming. */
json_t *relay_llm_managed_stream_final_response(const relay_llm_managed_stream_t *s);

/* PoP: __del__ @ agent/relay_llm.py:ManagedLlmStream.__del__ */
void relay_llm_managed_stream_free(relay_llm_managed_stream_t *s);

/* ── AnthropicStreamAccumulator ────────────────────────────────────────── */

/* __init__ @ agent/relay_llm.py:AnthropicStreamAccumulator.__init__ — typedef above. */

/* PoP: __init__ @ agent/relay_llm.py:AnthropicStreamAccumulator.__init__ */
anthropic_stream_accumulator_t *anthropic_stream_accumulator_new(void);
void anthropic_stream_accumulator_free(anthropic_stream_accumulator_t *acc);

/* PoP: observe @ agent/relay_llm.py:AnthropicStreamAccumulator.observe */
void anthropic_stream_accumulator_observe(anthropic_stream_accumulator_t *acc, const json_t *event);

/* PoP: finalize @ agent/relay_llm.py:AnthropicStreamAccumulator.finalize */
json_t *anthropic_stream_accumulator_finalize(const anthropic_stream_accumulator_t *acc);

/* PoP: response @ agent/relay_llm.py:AnthropicStreamAccumulator.response */
json_t *anthropic_stream_accumulator_response(const anthropic_stream_accumulator_t *acc,
                                              const json_t *base);

#ifdef __cplusplus
}
#endif
#endif /* PORT_AGENT_RELAY_LLM_H */
