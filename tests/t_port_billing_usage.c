/*
 * t_port_billing_usage.c — differential harness for src/agent/billing_usage.c, the C11 port of
 * hermes-agent/agent/billing_usage.py.
 *
 * Reads JSON LINES from stdin (or argv[1]) and emits one JSON object per line:
 *   {"op":"renews","case":c,"in":{"value":s|null},"out":s|null}
 *   {"op":"model","case":c,"in":{"account":{...}|null},"out":<UsageModel projection>}
 *
 * `out` is the port's answer. tests/oracle_billing_usage.py recomputes it from the LIVE
 * agent.billing_usage module (format_renews / usage_model_from_account).
 *
 * The `model` account object is the JSON form of NousPortalAccountInfo: logged_in,
 * paid_service_access, paid_service_access_info{subscription_credits_remaining,
 * purchased_credits_remaining, total_usable_credits}, subscription{plan, monthly_credits,
 * current_period_end}, usage_window{gauges:[...]}.
 *
 * WHY THE INPUT FORMAT CHANGED: the previous harness read a bespoke text fixture from argv[1],
 * which neither gate runner supplies (tests/bake_all_oracles.py and
 * tests/watercup/record_expected.py feed the JSONL fixture on STDIN). It could not be measured.
 */

#include "billing_usage.h"
#include "hermes_json.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *read_line_alloc(FILE *fp) {
    char *line = NULL;
    size_t cap = 0;
    ssize_t n = getline(&line, &cap, fp);
    if (n < 0) { free(line); return NULL; }
    while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r')) line[--n] = '\0';
    return line;
}

/* One UsageBar as the oracle projects it. json_number prints integral values without ".0", so
 * pct_used stays an int and the dollars stay doubles. */
static json_t *bar_json(const usage_bar_t *b, const char *kind) {
    if (!b) return json_null();
    int pct = 0;
    bool has_pct = usage_bar_pct_used(b, &pct);
    json_t *o = json_object();
    json_set(o, "kind", json_string(kind));
    json_set(o, "remaining_usd", json_number(usage_bar_remaining(b)));
    json_set(o, "total_usd", json_number(usage_bar_total(b)));
    json_set(o, "spent_usd", json_number(usage_bar_spent(b)));
    json_set(o, "pct_used", has_pct ? json_number(pct) : json_null());
    json_set(o, "fill_fraction", json_number(usage_bar_fill_fraction(b)));
    return o;
}

int main(int argc, char **argv) {
    FILE *fp = stdin;
    if (argc > 1) {
        fp = fopen(argv[1], "r");
        if (!fp) { fprintf(stderr, "cannot open %s\n", argv[1]); return 2; }
    }
    setvbuf(stdout, NULL, _IOFBF, 1u << 20);

    char *line;
    while ((line = read_line_alloc(fp)) != NULL) {
        if (!*line || line[0] == '#') { free(line); continue; }
        json_t *c = json_parse(line, NULL);
        free(line);
        if (!c || c->type != JSON_OBJECT) { json_free(c); continue; }

        const char *op = json_get_str(c, "op", json_get_str(c, "func", NULL));
        const char *case_id = json_get_str(c, "case", NULL);
        json_t *in = json_obj_get(c, "in");
        if (!op) { json_free(c); continue; }

        json_t *out = NULL;
        if (strcmp(op, "renews") == 0) {
            json_t *v = json_obj_get(in, "value");
            const char *text = (v && v->type == JSON_STRING) ? v->str_val : NULL;
            char *disp = billing_usage_format_renews(text);
            out = disp ? json_string(disp) : json_null();
            free(disp);
        } else if (strcmp(op, "model") == 0) {
            json_t *acct = json_obj_get(in, "account");
            usage_model_t *m = usage_model_from_account(acct);
            if (!m) {
                out = json_null();
            } else {
                out = json_object();
                json_set(out, "available", json_bool(usage_model_available(m)));
                json_set(out, "status", json_string(usage_model_status(m)));
                json_set(out, "plan_name",
                         usage_model_plan_name(m) ? json_string(usage_model_plan_name(m)) : json_null());
                json_set(out, "renews_at",
                         usage_model_renews_at(m) ? json_string(usage_model_renews_at(m)) : json_null());
                json_set(out, "renews_display",
                         usage_model_renews_display(m) ? json_string(usage_model_renews_display(m))
                                                       : json_null());
                json_set(out, "subscription_remaining_usd",
                         usage_model_has_subscription_remaining(m)
                             ? json_number(usage_model_subscription_remaining(m)) : json_null());
                json_set(out, "topup_remaining_usd",
                         usage_model_has_topup_remaining(m)
                             ? json_number(usage_model_topup_remaining(m)) : json_null());
                json_set(out, "total_spendable_usd",
                         usage_model_has_total_spendable(m)
                             ? json_number(usage_model_total_spendable(m)) : json_null());
                json_set(out, "has_topup", json_bool(usage_model_has_topup(m)));
                json_set(out, "plan_bar", bar_json(usage_model_plan_bar(m), "plan"));
                json_set(out, "topup_bar", bar_json(usage_model_topup_bar(m), "topup"));
                usage_model_free(m);
            }
        } else {
            json_free(c);
            continue;
        }

        json_t *rec = json_object();
        json_set(rec, "op", json_string(op));
        json_set(rec, "case", case_id ? json_string(case_id) : json_null());
        json_set(rec, "in", in ? json_copy(in) : json_object());
        json_set(rec, "out", out);
        char *s = json_serialize(rec);
        if (s) { fputs(s, stdout); fputc('\n', stdout); free(s); }
        json_free(rec);
        json_free(c);
    }
    if (fp != stdin) fclose(fp);
    return 0;
}
