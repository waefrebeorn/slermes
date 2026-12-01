/*
 * t_port_billing_links.c — differential harness for src/agent/billing_links.c, the C11 port of
 * hermes-agent/agent/billing_links.py.
 *
 * Reads JSON LINES from stdin (or argv[1]) and emits one JSON object per line:
 *   {"op":"is_nous","case":c,"in":{"provider":s,"base_url":s},"out":bool}
 *   {"op":"build","case":c,"in":{provider,base_url,model,message},"out":<BillingBlock.to_dict()>}
 *
 * `out` is the port's answer; tests/oracle_billing_links.py recomputes it from the LIVE
 * agent.billing_links module (is_nous_inference_route / build_billing_block(...).to_dict()).
 *
 * WHY THE INPUT FORMAT CHANGED: the previous harness read a bespoke text fixture from argv[1],
 * which neither gate runner supplies (tests/bake_all_oracles.py and
 * tests/watercup/record_expected.py feed the JSONL fixture on STDIN). It could not be measured.
 */

#include "billing_links.h"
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

/* Python string-or-None: an absent/null key becomes "" (the dataclass fields are never None). */
static const char *str_or_empty(json_t *obj, const char *key) {
    const char *v = json_get_str(obj, key, NULL);
    return v ? v : "";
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
        if (strcmp(op, "is_nous") == 0) {
            const char *prov = str_or_empty(in, "provider");
            const char *bu = str_or_empty(in, "base_url");
            out = json_bool(billing_links_is_nous_inference_route(prov, bu));
        } else if (strcmp(op, "build") == 0) {
            const char *prov = str_or_empty(in, "provider");
            const char *bu = str_or_empty(in, "base_url");
            const char *mdl = str_or_empty(in, "model");
            const char *msg = str_or_empty(in, "message");
            billing_block_t *b = billing_block_build(prov, bu, mdl, msg);
            char *js = billing_block_to_json(b);
            /* Re-parse so the block's own to_json output is what gets graded. */
            out = js ? json_parse(js, NULL) : NULL;
            if (!out) out = json_object();
            free(js);
            billing_block_free(b);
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
