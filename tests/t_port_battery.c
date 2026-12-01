/*
 * t_port_battery.c — differential harness for src/agent/battery.c, the C11 port of
 * hermes-agent/agent/battery.py.
 *
 * Reads JSON LINES from stdin (or argv[1]) and emits one JSON object per line:
 *   {"op":"status","case":<id>,"in":{"available":b,"percent":i|null,"plugged":b|null},
 *    "out":{"available":b,"percent":i|null,"plugged":b|null,
 *           "category":s,"glyph":s,"format":s}}
 *
 * `out` is the port's answer. tests/oracle_battery.py recomputes the same projection from the
 * LIVE agent.battery module and grades the two.
 *
 * WHY THE INPUT FORMAT CHANGED: the first version read a bespoke text fixture ("status true 82
 * false") from argv[1], which no gate runner feeds -- tests/bake_all_oracles.py and
 * tests/watercup/record_expected.py both drive the binary with the JSONL fixture on STDIN. That
 * harness could not be measured at all: it exited rc=2 with no output and the area read as
 * "harness produced nothing".
 */

#include "battery.h"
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
        if (!op || strcmp(op, "status") != 0) {
            /* Unknown op: emit nothing so the case-count guard in the baker fails loudly. */
            json_free(c);
            continue;
        }

        /* ---- decode the reading (percent/plugged are Optional in the dataclass) ---- */
        bool available = json_get_bool(in, "available", false);

        int pct_v = 0;
        bool has_pct = false;
        json_t *pct_node = json_obj_get(in, "percent");
        if (pct_node && pct_node->type == JSON_NUMBER) {
            pct_v = (int)pct_node->num_val;
            has_pct = true;
        }

        bool pl_v = false;
        bool has_pl = false;
        json_t *pl_node = json_obj_get(in, "plugged");
        if (pl_node && pl_node->type == JSON_BOOL) {
            pl_v = pl_node->bool_val;
            has_pl = true;
        }

        battery_status_t *st = battery_status_make(
            available, has_pct ? &pct_v : NULL, has_pl ? &pl_v : NULL);

        int out_pct = 0;
        bool got_pct = battery_status_percent(st, &out_pct);
        bool out_pl = false;
        bool got_pl = battery_status_plugged(st, &out_pl);
        char *fmt = format_battery(st);

        json_t *out = json_object();
        json_set(out, "available", json_bool(battery_status_available(st)));
        json_set(out, "percent", got_pct ? json_number(out_pct) : json_null());
        json_set(out, "plugged", got_pl ? json_bool(out_pl) : json_null());
        json_set(out, "category", json_string(battery_category(st)));
        json_set(out, "glyph", json_string(battery_glyph(st)));
        json_set(out, "format", json_string(fmt ? fmt : ""));
        free(fmt);

        json_t *rec = json_object();
        json_set(rec, "op", json_string("status"));
        json_set(rec, "case", case_id ? json_string(case_id) : json_null());
        json_set(rec, "in", in ? json_copy(in) : json_object());
        json_set(rec, "out", out);
        char *js = json_serialize(rec);
        if (js) { fputs(js, stdout); fputc('\n', stdout); free(js); }
        json_free(rec);

        battery_status_free(st);
        json_free(c);
    }
    if (fp != stdin) fclose(fp);
    return 0;
}
