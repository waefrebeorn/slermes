/* Curated integration oracle harness for src/tools/port_url_safety_helpers.c
 * (tools/url_safety.py). Two modes:
 *
 *  argv[1] given      -> JSON array fixture, each element {"op":<cfunc>, "value":<input-string>}
 *                        (the original curated protocol; run_oracle.sh diffs byte-for-byte).
 *  no argv (stdin)    -> one case per line, echoed back with its answer -- the protocol
 *                        tests/oracle_url_safety_helpers.py replays and tests/bake_all_oracles.py
 *                        feeds:
 *                          {"func":"allows_private_ip","case":..,"host":..,"scheme":..} -> "out":bool
 *
 * Curated mapping (verified by reading both sources):
 *   tools_url_safety_has_sensitive_query_params(const char*) -> has_sensitive_query_params(url:str)->bool
 *   tools_url_safety_allows_private_ip_resolution(hostname, scheme)
 *       -> _allows_private_ip_resolution(hostname:str, scheme:str)->bool
 * The oracle measured `_allows_private_ip_resolution` while this harness only exposed the
 * query-param op, so the area reported 0 cases; the op now exists.
 */
#include "hermes_core_types.h"
#include "hermes_json.h"
#include "url_safety_helpers.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern bool tools_url_safety_has_sensitive_query_params(const char *);
extern bool tools_url_safety_allows_private_ip_resolution(const char *, const char *);

static char *read_all(const char *path){
    FILE *f = fopen(path, "rb"); if (!f) return NULL;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    if (n < 0) { fclose(f); return NULL; }
    char *buf = (char *)malloc((size_t)n + 1); if (!buf) { fclose(f); return NULL; }
    size_t r = fread(buf, 1, (size_t)n, f); buf[r] = '\0'; fclose(f); return buf;
}

static json_t *emit_has_sensitive(const json_t *c){
    const char *value = json_get_str(c, "value", "");
    int v = (int)tools_url_safety_has_sensitive_query_params(value);
    json_t *o = json_new_object();
    json_set(o, "fn", json_string("tools_url_safety_has_sensitive_query_params"));
    json_set(o, "out", json_bool(v));
    return o;
}

/* ── stdin JSONL mode (the oracle's protocol) ───────────────────────────────── */
static void jsonl_case(json_t *c){
    const char *func = json_get_str(c, "func", "");
    json_t *in = json_obj_get(c, "in");
    json_t *o = json_new_object();
    json_object_set(o, "func", json_string(func));
    if (json_obj_get(c, "case"))
        json_object_set(o, "case", json_copy(json_obj_get(c, "case")));
    if (in) json_object_set(o, "in", json_copy(in));
    if (strcmp(func, "allows_private_ip") == 0){
        const char *host = in ? json_get_str(in, "host", "") : "";
        const char *scheme = in ? json_get_str(in, "scheme", "") : "";
        json_object_set(o, "out",
                        json_bool(tools_url_safety_allows_private_ip_resolution(host, scheme)));
    } else if (strcmp(func, "has_sensitive_query_params") == 0){
        const char *value = in ? json_get_str(in, "value", "") : "";
        json_object_set(o, "out",
                        json_bool(tools_url_safety_has_sensitive_query_params(value)));
    } else {
        json_object_set(o, "out", json_new_null());
    }
    char *ser = json_serialize(o);
    printf("%s\n", ser);
    free(ser);
    json_free(o);
}

static void jsonl_mode(void){
    char line[262144];
    while (fgets(line, sizeof(line), stdin)){
        if (line[0] != '{') continue;
        json_t *c = json_parse(line, NULL);
        if (!c) continue;
        jsonl_case(c);
        json_free(c);
    }
}

int main(int argc, char **argv){
    if (argc < 2){ jsonl_mode(); return 0; }
    char *input = read_all(argv[1]);
    if (!input) { fprintf(stderr, "cannot read %s\n", argv[1]); return 2; }
    char *err = NULL; json_t *root = json_parse(input, &err);
    if (err) { fprintf(stderr, "parse error: %s\n", err); free(err); free(input); return 2; }
    if (root->type != JSON_ARRAY) { fprintf(stderr, "fixture must be a JSON array\n"); free(input); return 2; }
    int n = json_array_size(root);
    for (int i = 0; i < n; i++){
        json_t *c = json_get(root, i);
        const char *op = json_get_str(c, "op", "");
        json_t *o = NULL;
        if (strcmp(op, "tools_url_safety_has_sensitive_query_params") == 0) o = emit_has_sensitive(c);
        else { o = json_new_object(); json_set(o, "fn", json_string(op)); }
        char *ser = json_serialize(o); printf("%s\n", ser); free(ser); json_free(o);
    }
    json_free(root); free(input); return 0;
}
