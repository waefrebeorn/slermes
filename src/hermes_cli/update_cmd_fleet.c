/*
 * update_cmd_fleet.c — C home for upstream Hermes hermes_cli/update_cmd_fleet.py.
 *
 * PoP: w15_updatecmd_1b7d31_is_serve_or_dashboard_unit @ hermes_cli/update_cmd_fleet.py:_is_serve_or_dashboard_unit
 * PoP: w15_updatecmd_1b7d31_is_hermes_gateway_unit @ hermes_cli/update_cmd_fleet.py:_is_hermes_gateway_unit
 * PoP: w15_updatecmd_1b7d31_receipt_looks_unfinished @ hermes_cli/update_cmd_fleet.py:_receipt_looks_unfinished
 * PoP: w15_updatecmd_1b7d31_restart_phase_failure_is_incomplete @ hermes_cli/update_cmd_fleet.py:_restart_phase_failure_is_incomplete
 */
#include "hermes_json.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "noc_w15_updatecmd_1b7d31.h"

static char *dupstr(const char *s) {
    size_t n = strlen(s ? s : "") + 1;
    char *p = (char *)malloc(n);
    if (p) memcpy(p, s ? s : "", n);
    return p;
}

static int is_none(const json_t *v) {
    return !v || v->type == JSON_NULL;
}

static int truthy(const json_t *v) {
    if (!v || v->type == JSON_NULL) return 0;
    switch (v->type) {
        case JSON_BOOL: return v->bool_val ? 1 : 0;
        case JSON_NUMBER: return v->num_val != 0.0;
        case JSON_STRING: return v->str_val && v->str_val[0] != '\0';
        case JSON_ARRAY: case JSON_OBJECT: return v->c.count > 0;
        default: return 0;
    }
}

json_t *w15_updatecmd_1b7d31_is_serve_or_dashboard_unit(const char *unit) {
    const char *u = unit ? unit : "";
    int ok = !strcmp(u, "hermes-serve.service")
        || !strncmp(u, "hermes-serve-", 13)
        || !strcmp(u, "hermes-dashboard.service")
        || !strncmp(u, "hermes-dashboard-", 17);
    return json_bool(ok);
}

json_t *w15_updatecmd_1b7d31_is_hermes_gateway_unit(const char *unit) {
    const char *u = unit ? unit : "";
    int ok = !strcmp(u, "hermes-gateway.service")
        || !strncmp(u, "hermes-gateway-", 15);
    if (!ok) {
        json_t *inner = w15_updatecmd_1b7d31_is_serve_or_dashboard_unit(u);
        ok = inner && inner->bool_val;
        json_free(inner);
    }
    return json_bool(ok);
}

json_t *w15_updatecmd_1b7d31_receipt_looks_unfinished(const json_t *receipt) {
    const json_t *obj = (receipt && receipt->type == JSON_OBJECT) ? receipt : NULL;
    const json_t *ec = obj ? json_obj_get(obj, "exit_code") : NULL;
    int ec_zero_or_none = is_none(ec) || (ec->type == JSON_NUMBER && ec->num_val == 0.0);
    const json_t *outcome = obj ? json_obj_get(obj, "outcome") : NULL;
    const char *outs = (outcome && outcome->type == JSON_STRING && outcome->str_val) ? outcome->str_val : "";
    int unfinished = !ec_zero_or_none
        || !strcmp(outs, "failed") || !strcmp(outs, "partial") || !strcmp(outs, "running");
    if (unfinished) return json_bool(true);
    const json_t *gr = obj ? json_obj_get(obj, "gateway_restart") : NULL;
    if (gr && gr->type == JSON_OBJECT && truthy(json_obj_get(gr, "incomplete"))) return json_bool(true);
    int succeeded = (ec && ec->type == JSON_NUMBER && ec->num_val == 0.0) || !strcmp(outs, "success");
    const json_t *sr = obj ? json_obj_get(obj, "stop_reason") : NULL;
    return json_bool(truthy(sr) && !succeeded);
}

/* PoP: _receipt_looks_unfinished @ hermes_cli/update_cmd_fleet.py (faithful)
 * receipt is a json value (NULL = Python None). Returns 1/0, or -1
 * with *exc_type set to the Python exception name ("AttributeError"
 * for non-dict receipts, whose .get does not exist). Equality arms
 * mirror Python `in (0, None)` / `== 0`: False equals 0, the string
 * "0" does not, True does not. The older w15 port above diverges on
 * bool exit codes (any non-number reads unfinished). */
static int ucf_eq_zero_py(const json_t *v) {
    if (!v) return 0;
    if (v->type == JSON_NUMBER) return v->num_val == 0.0;
    if (v->type == JSON_BOOL) return !v->bool_val;
    return 0;
}

int ucf_receipt_looks_unfinished(const json_t *receipt, const char **exc_type) {
    if (exc_type) *exc_type = NULL;
    if (!receipt || receipt->type != JSON_OBJECT) {
        if (exc_type) *exc_type = "AttributeError";
        return -1;
    }
    const json_t *exit_code = json_obj_get(receipt, "exit_code");
    const json_t *outcome = json_obj_get(receipt, "outcome");
    int exit_in = is_none(exit_code) || ucf_eq_zero_py(exit_code);
    int outcome_bad = outcome && outcome->type == JSON_STRING && outcome->str_val &&
        (strcmp(outcome->str_val, "failed") == 0 ||
         strcmp(outcome->str_val, "partial") == 0 ||
         strcmp(outcome->str_val, "running") == 0);
    if (!exit_in || outcome_bad) return 1;
    const json_t *gr = json_obj_get(receipt, "gateway_restart");
    if (gr && gr->type == JSON_OBJECT && truthy(json_obj_get(gr, "incomplete")))
        return 1;
    int succeeded = ucf_eq_zero_py(exit_code) ||
        (outcome && outcome->type == JSON_STRING && outcome->str_val &&
         strcmp(outcome->str_val, "success") == 0);
    return truthy(json_obj_get(receipt, "stop_reason")) && !succeeded ? 1 : 0;
}

/* PoP: _receipt_reports_stale_runtime @ hermes_cli/update_cmd_fleet.py
 * receipt/expected/current are json values (NULL = Python None;
 * current is the _current_checkout_sha seam return). Returns
 * 1/0, or -1 with *exc_type set ("TypeError" for a scalar
 * non-iterable plan.runtimes). row_is_external is the real
 * update_receipt predicate: state == "external". */
static void ucf_py_str(const json_t *v, char *buf, size_t bufsz) {
    if (!v || v->type == JSON_NULL) { snprintf(buf, bufsz, "None"); return; }
    if (v->type == JSON_STRING) { snprintf(buf, bufsz, "%s", v->str_val ? v->str_val : ""); return; }
    if (v->type == JSON_BOOL) { snprintf(buf, bufsz, "%s", v->bool_val ? "True" : "False"); return; }
    if (v->type == JSON_NUMBER) {
        if (v->num_val == (double)(long long)v->num_val)
            snprintf(buf, bufsz, "%lld", (long long)v->num_val);
        else
            snprintf(buf, bufsz, "%.17g", v->num_val);
        return;
    }
    snprintf(buf, bufsz, "?");
}

static int ucf_sha_mismatch(const json_t *code_sha, const char *expected_s) {
    if (!truthy(code_sha)) return 0;
    char buf[512];
    ucf_py_str(code_sha, buf, sizeof(buf));
    return strcmp(buf, expected_s) != 0;
}

int ucf_receipt_reports_stale_runtime(const json_t *receipt, const json_t *expected_arg,
                                      const json_t *current_sha, const char **exc_type) {
    if (exc_type) *exc_type = NULL;
    if (!receipt || receipt->type != JSON_OBJECT) return 0;
    const json_t *expected = truthy(expected_arg) ? expected_arg : current_sha;
    if (!truthy(expected)) return 0;
    char expected_s[512];
    ucf_py_str(expected, expected_s, sizeof(expected_s));
    const json_t *fleet = json_obj_get(receipt, "fleet");
    if (fleet && fleet->type == JSON_ARRAY && fleet->c.count > 0) {
        for (size_t i = 0; i < fleet->c.count; i++) {
            const json_t *e = json_get(fleet, i);
            if (!e || e->type != JSON_OBJECT) continue;
            const json_t *st = json_obj_get(e, "state");
            const char *sts = (st && st->type == JSON_STRING && st->str_val) ? st->str_val : NULL;
            if (sts && strcmp(sts, "external") == 0) continue;
            if (sts && strcmp(sts, "stale") == 0) return 1;
            if (ucf_sha_mismatch(json_obj_get(e, "code_sha"), expected_s)) return 1;
        }
        return 0;
    }
    if (!ucf_receipt_looks_unfinished(receipt, NULL)) return 0;
    const json_t *plan = json_obj_get(receipt, "plan");
    if (!plan || plan->type != JSON_OBJECT) return 0;
    const json_t *rts = json_obj_get(plan, "runtimes");
    if (!rts || rts->type == JSON_NULL) return 0;
    if (rts->type == JSON_ARRAY) {
        for (size_t i = 0; i < rts->c.count; i++) {
            const json_t *rt = json_get(rts, i);
            if (rt && rt->type == JSON_OBJECT &&
                ucf_sha_mismatch(json_obj_get(rt, "code_sha"), expected_s))
                return 1;
        }
        return 0;
    }
    if (rts->type == JSON_STRING || rts->type == JSON_OBJECT) return 0;
    if (exc_type) *exc_type = "TypeError";
    return -1;
}

json_t *w15_updatecmd_1b7d31_restart_phase_failure_is_incomplete(const json_t *surviving,
                                                                const json_t *pre_restart_pids) {
    if (is_none(surviving) || truthy(surviving)) return json_bool(true);
    return json_bool(is_none(pre_restart_pids) || truthy(pre_restart_pids));
}

void hermes_cli_update_cmd_fleet_port_pending(void) { (void)0; }
