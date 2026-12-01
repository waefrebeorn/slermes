#ifndef NOC_W14_DELEGATION_58AC47_H
#define NOC_W14_DELEGATION_58AC47_H

struct json_t;

#ifdef __cplusplus
extern "C" {
#endif

/* PoP: w14_delegation_58ac47_redact_child_text @ tools/delegation_redaction.py:redact_child_text */
struct json_t *w14_delegation_58ac47_redact_child_text(const struct json_t *text, int force);
/* PoP: w14_delegation_58ac47_redact_child_value @ tools/delegation_redaction.py:redact_child_value */
struct json_t *w14_delegation_58ac47_redact_child_value(const struct json_t *value, int force);
/* PoP: w14_delegation_58ac47_redact_child_result @ tools/delegation_redaction.py:redact_child_result */
struct json_t *w14_delegation_58ac47_redact_child_result(const struct json_t *result, const struct json_t *output_schema, int force);
/* PoP: w14_delegation_58ac47_redact_completion_event @ tools/delegation_redaction.py:redact_completion_event */
struct json_t *w14_delegation_58ac47_redact_completion_event(const struct json_t *event, int force);

/* Seam for agent/subagents/redaction.py:186 `from agent.subagents.output_schema import validate_output`.
   Returns 1 when the redacted summary validates, 0 when it does not, and fills *errors with the message list the
   reference would put in `schema_errors`. A harness that does not define it links against the weak default below,
   which answers -1 ("validator unavailable") so the port cannot silently claim a redacted summary is valid. */
int w14_delegation_58ac47_validate_output(const char *summary, const struct json_t *schema,
                                          struct json_t **errors);
int w14_delegation_58ac47__default_validate_output(const char *summary, const struct json_t *schema,
                                                   struct json_t **errors);

#ifdef __cplusplus
}
#endif
#endif /* NOC_W14_DELEGATION_58AC47_H */
