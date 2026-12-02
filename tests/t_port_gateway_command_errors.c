/*
 * t_port_gateway_command_errors.c — oracle harness for
 * hermes_cli/gateway_command_errors.py (ported to src/hermes_cli/gateway_command_errors.c).
 *
 * The previous version of this file was written against an API the port does not have
 * (port_gateway_command_errors.h / gce_explain_service_failure), so it could never build and the area
 * never reached a measurement. This one drives the functions the port actually exports:
 *   w22_gatewaycom_7a0702_verb_for(json cmd)
 *   w22_gatewaycom_7a0702_explain(kind, json cmd, json returncode)
 *
 * The table is fixed, so the fixture is the list of case names in the same order. Every case is a real
 * exception shape the reference explains, including negative return codes, where str(exc) goes through
 * CPython's signal table.
 */
#include "noc_w22_gatewaycom_7a0702.h"
#include "hermes_json.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void emit_str(const char *s)
{
    if (!s) { fputs("null", stdout); return; }
    fputc('"', stdout);
    for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
        switch (*p) {
        case '"':  fputs("\\\"", stdout); break;
        case '\\': fputs("\\\\", stdout); break;
        case '\n': fputs("\\n", stdout); break;
        case '\r': fputs("\\r", stdout); break;
        case '\t': fputs("\\t", stdout); break;
        default:
            if (*p < 0x20) printf("\\u%04x", *p);
            else fputc((char)*p, stdout);
        }
    }
    fputc('"', stdout);
}

static void emit_verb(const char *name, json_t *cmd)
{
    printf("{\"case\":\"%s\",\"verb\":", name);
    emit_str(w22_gatewaycom_7a0702_verb_for(cmd));
    fputs("}\n", stdout);
}

static void emit_explain(const char *name, const char *kind, json_t *cmd, json_t *rc)
{
    json_t *lines = w22_gatewaycom_7a0702_explain(kind, cmd, rc);
    printf("{\"case\":\"%s\",\"lines\":", name);
    if (!lines) {
        fputs("null", stdout);
    } else {
        char *ser = json_serialize(lines);
        fputs(ser ? ser : "null", stdout);
        free(ser);
        json_free(lines);
    }
    fputs("}\n", stdout);
}

static json_t *str_arr(const char *const *items, int n)
{
    json_t *a = json_array();
    for (int i = 0; i < n; i++) json_append(a, json_string(items[i]));
    return a;
}

int main(void)
{
    static const char *SYS_START[]   = { "systemctl", "--user", "start", "hermes-gateway" };
    static const char *SYS_STOP[]    = { "systemctl", "--user", "stop", "hermes-gateway" };
    static const char *SYS_RESTART[] = { "systemctl", "--user", "restart", "hermes-gateway" };
    static const char *SYS_STATUS[]  = { "systemctl", "--user", "status", "hermes-gateway" };

    setvbuf(stdout, NULL, _IOFBF, 1u << 20);

    /* verb_for over the shapes the reference can see: a list, a string, None. */
    { json_t *c = str_arr(SYS_START, 4);   emit_verb("verb_list_start", c);   json_free(c); }
    { json_t *c = str_arr(SYS_STOP, 4);    emit_verb("verb_list_stop", c);    json_free(c); }
    { json_t *c = str_arr(SYS_RESTART, 4); emit_verb("verb_list_restart", c); json_free(c); }
    { json_t *c = str_arr(SYS_STATUS, 4);  emit_verb("verb_list_none", c);    json_free(c); }
    { json_t *c = json_string("systemctl --user restart hermes-gateway");
      emit_verb("verb_str_restart", c); json_free(c); }
    { json_t *c = json_string("  systemctl\t--user\nstop  hermes-gateway");
      emit_verb("verb_str_whitespace", c); json_free(c); }
    { json_t *c = json_string("restarting-gateway");
      emit_verb("verb_str_substring", c); json_free(c); }
    { json_t *c = json_string("");
      emit_verb("verb_str_empty", c); json_free(c); }
    emit_verb("verb_null", NULL);

    /* explain: the no-systemctl copy, the null answer, and the non-zero exits. */
    emit_explain("no_systemctl", "unavailable", NULL, NULL);
    emit_explain("unexplained", "other", NULL, NULL);

    { json_t *c = str_arr(SYS_START, 4);   json_t *rc = json_number(1);
      emit_explain("failed_start", "cpe", c, rc); json_free(c); json_free(rc); }
    { json_t *c = str_arr(SYS_STOP, 4);    json_t *rc = json_number(3);
      emit_explain("failed_stop", "cpe", c, rc); json_free(c); json_free(rc); }
    { json_t *c = str_arr(SYS_RESTART, 4); json_t *rc = json_number(1);
      emit_explain("failed_restart", "cpe", c, rc); json_free(c); json_free(rc); }
    { json_t *c = str_arr(SYS_STATUS, 4);  json_t *rc = json_number(5);
      emit_explain("failed_noverb", "cpe", c, rc); json_free(c); json_free(rc); }
    { json_t *c = json_string("systemctl --user stop hermes-gateway");
      json_t *rc = json_number(2);
      emit_explain("failed_str_cmd", "cpe", c, rc); json_free(c); json_free(rc); }
    { json_t *c = str_arr(SYS_START, 4);   json_t *rc = json_number(-15);
      emit_explain("failed_signal_term", "cpe", c, rc); json_free(c); json_free(rc); }
    { json_t *c = str_arr(SYS_START, 4);   json_t *rc = json_number(-9);
      emit_explain("failed_signal_kill", "cpe", c, rc); json_free(c); json_free(rc); }
    { json_t *c = str_arr(SYS_START, 4);   json_t *rc = json_string("7");
      emit_explain("failed_rc_string", "cpe", c, rc); json_free(c); json_free(rc); }
    return 0;
}
