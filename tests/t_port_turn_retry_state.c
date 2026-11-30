/* t_port_turn_retry_state.c -- oracle harness for agent/turn_retry_state.*
 *
 * Verifies INDEX CORRECTNESS end-to-end: for each of the 23 dataclass fields,
 * set exactly that one flag and snapshot all 23 through turn_retry_state_fields().
 * A getter or setter wired to the wrong IDX_ slot shows up immediately, which no
 * compile can catch across 23 near-identical accessors.
 *
 * Case order mirrors tests/fixtures/turn_retry_state.jsonl (23 set-cases, then a
 * fresh-state case). Emits one JSON line per case. */
#include "../src/agent/turn_retry_state.c"

#include <stdio.h>
#include <string.h>

static void jstr(const char *s) {
    putchar('"');
    for (; s && *s; s++) {
        if (*s == '"' || *s == '\\') { putchar('\\'); putchar(*s); }
        else putchar(*s);
    }
    putchar('"');
}

static int cs = 0;

typedef void (*setter_fn)(turn_retry_state_t *, bool);

/* The setter is called THROUGH ITS ACCESSOR, not by writing s->f[] directly:
 * a setter wired to the wrong IDX_ slot is the defect this gate exists for,
 * and writing the array in the harness would hide it. */
#define SETTER_ROW(f) { #f, turn_retry_state_set_##f }
static const struct { const char *name; setter_fn fn; } SETTERS[] = {
    SETTER_ROW(codex_auth_retry_attempted),
    SETTER_ROW(anthropic_auth_retry_attempted),
    SETTER_ROW(nous_auth_retry_attempted),
    SETTER_ROW(nous_paid_entitlement_refresh_attempted),
    SETTER_ROW(welcome_model_switch_attempted),
    SETTER_ROW(welcome_route_heal_attempted),
    SETTER_ROW(provider_auth_refresh_attempted),
    SETTER_ROW(provider_stale_refresh_attempted),
    SETTER_ROW(vertex_auth_retry_attempted),
    SETTER_ROW(thinking_sig_retry_attempted),
    SETTER_ROW(native_compaction_reject_retry_attempted),
    SETTER_ROW(image_shrink_retry_attempted),
    SETTER_ROW(multimodal_tool_content_retry_attempted),
    SETTER_ROW(oauth_1m_beta_retry_attempted),
    SETTER_ROW(llama_cpp_grammar_retry_attempted),
    SETTER_ROW(primary_recovery_attempted),
    SETTER_ROW(has_retried_429),
    SETTER_ROW(affordable_402_clamp_attempted),
    SETTER_ROW(auth_failover_attempted),
    SETTER_ROW(restart_with_compressed_messages),
    SETTER_ROW(restart_with_length_continuation),
    SETTER_ROW(restart_with_rebuilt_messages),
    SETTER_ROW(restart_with_redirected_messages),
};

static void emit(const char *set_name) {
    turn_retry_state_t *s = turn_retry_state_create();
    if (set_name) {
        for (size_t i = 0; i < sizeof(SETTERS)/sizeof(SETTERS[0]); i++)
            if (strcmp(SETTERS[i].name, set_name) == 0) { SETTERS[i].fn(s, true); break; }
    }
    size_t n = 0;
    turn_retry_field_t *a = turn_retry_state_fields(s, &n);
    printf("{\"case\":%d,\"fn\":\"fields\",\"in\":{\"set\":", ++cs);
    if (set_name) jstr(set_name); else printf("null");
    printf("},\"out\":{");
    for (size_t i = 0; i < n; i++) {
        if (i) putchar(',');
        jstr(a[i].name);
        printf(":%s", a[i].value ? "true" : "false");
    }
    printf("}}\n");
    fflush(stdout);
    turn_retry_state_fields_free(a);
    turn_retry_state_free(s);
}

/* Int families. Values are compared as numbers, with -1 standing for Python's None,
 * so a "0 means unset" confusion shows up as a mismatch instead of passing quietly. */
static void emit_ints(const char *visit_field, int visit_value, int cycles) {
    turn_retry_state_t *s = turn_retry_state_create();
    if (visit_field) {
        if (strcmp(visit_field, "invalid_encrypted_content_retry_visit") == 0)
            turn_retry_state_set_invalid_encrypted_content_retry_visit(s, visit_value);
        else if (strcmp(visit_field, "reasoning_mandatory_retry_visit") == 0)
            turn_retry_state_set_reasoning_mandatory_retry_visit(s, visit_value);
    }
    if (cycles >= 0) turn_retry_state_set_auto_recovery_cycles_used(s, cycles);
    printf("{\"case\":%d,\"fn\":\"ints\",\"in\":{\"visit_field\":", ++cs);
    if (visit_field) jstr(visit_field); else printf("null");
    printf(",\"visit_value\":%d,\"cycles\":%d},\"out\":{\"invalid_encrypted_content_retry_visit\":%d,"
           "\"reasoning_mandatory_retry_visit\":%d,\"auto_recovery_cycles_used\":%d}}\n",
           visit_value, cycles,
           turn_retry_state_get_invalid_encrypted_content_retry_visit(s),
           turn_retry_state_get_reasoning_mandatory_retry_visit(s),
           turn_retry_state_get_auto_recovery_cycles_used(s));
    fflush(stdout);
    turn_retry_state_free(s);
}

int main(void) {
    static const char *F[] = {
        "codex_auth_retry_attempted",
        "anthropic_auth_retry_attempted",
        "nous_auth_retry_attempted",
        "nous_paid_entitlement_refresh_attempted",
        "welcome_model_switch_attempted",
        "welcome_route_heal_attempted",
        "provider_auth_refresh_attempted",
        "provider_stale_refresh_attempted",
        "vertex_auth_retry_attempted",
        "thinking_sig_retry_attempted",
        "native_compaction_reject_retry_attempted",
        "image_shrink_retry_attempted",
        "multimodal_tool_content_retry_attempted",
        "oauth_1m_beta_retry_attempted",
        "llama_cpp_grammar_retry_attempted",
        "primary_recovery_attempted",
        "has_retried_429",
        "affordable_402_clamp_attempted",
        "auth_failover_attempted",
        "restart_with_compressed_messages",
        "restart_with_length_continuation",
        "restart_with_rebuilt_messages",
        "restart_with_redirected_messages",
    };
    for (size_t i = 0; i < sizeof(F)/sizeof(F[0]); i++) emit(F[i]);
    emit(NULL);
    emit_ints(NULL, -1, -1);
    emit_ints("invalid_encrypted_content_retry_visit", 0, -1);
    emit_ints("invalid_encrypted_content_retry_visit", 7, -1);
    emit_ints("reasoning_mandatory_retry_visit", 3, -1);
    emit_ints(NULL, -1, 0);
    emit_ints(NULL, -1, 2);
    emit_ints("invalid_encrypted_content_retry_visit", 0, 2);
    return 0;
}
