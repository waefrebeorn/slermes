/* Harness for gateway/run_turn_context_overflow.py — inclusion compile. */
#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "run_turn_context_overflow.c"

typedef struct {
    int output_cap;
    int has_tokens;
    double tokens;
    double estimate;
    const char *classify;    /* NULL = the classifier raised */
} hio_t;

static int s_output_cap(const char *t, void *ud) { (void)t; return ((hio_t *)ud)->output_cap; }
static int s_tokens(const char *t, double *out, void *ud) {
    (void)t;
    hio_t *h = (hio_t *)ud;
    if (!h->has_tokens) return 0;
    *out = h->tokens;
    return 1;
}
static double s_estimate(const json_t *hist, void *ud) { (void)hist; return ((hio_t *)ud)->estimate; }
static const char *s_classify(const char *t, double approx, long n, void *ud) {
    (void)t; (void)approx; (void)n;
    return ((hio_t *)ud)->classify;
}

static void emit_key(const char *key, json_t *v) {
    char *s = v ? json_dumps(v, 0) : NULL;
    printf("\"%s\":", key);
    if (s) { fputs(s, stdout); free(s); }
    else fputs("null", stdout);
}

int main(void) {
    char line[262144];
    setvbuf(stdout, NULL, _IOFBF, 1u << 20);
    while (fgets(line, sizeof(line), stdin)) {
        if (!strchr(line, '{')) continue;
        json_t *in = json_parse(line, NULL);
        if (!in) continue;
        const char *func = json_get_str(in, "func", "");
        json_t *a = json_obj_get(in, "in");
        json_t *out = NULL;
        if (!strcmp(func, "overflow_verdict")) {
            out = json_bool(ctv_overflow_verdict(json_get_str(a, "reason", NULL),
                                                 json_get_str(a, "err", NULL),
                                                 (long)json_get_num(a, "history_len", 0)));
        } else if (!strcmp(func, "failure_result")) {
            out = json_bool(ctv_is_context_overflow_failure_result(json_obj_get(a, "result"),
                                                                   (long)json_get_num(a, "history_len", 0)));
        } else if (!strcmp(func, "exception")) {
            json_t *ios = a ? json_obj_get(a, "io") : NULL;
            hio_t h;
            memset(&h, 0, sizeof(h));
            json_t *cap = ios ? json_obj_get(ios, "is_output_cap") : NULL;
            h.output_cap = cap && cap->type == JSON_BOOL && cap->bool_val;
            json_t *tok = ios ? json_obj_get(ios, "parse_tokens") : NULL;
            if (tok && tok->type == JSON_NUMBER) { h.has_tokens = 1; h.tokens = tok->num_val; }
            json_t *est = ios ? json_obj_get(ios, "estimate") : NULL;
            h.estimate = (est && est->type == JSON_NUMBER) ? est->num_val : 0.0;
            h.classify = ios ? json_get_str(ios, "classify", NULL) : NULL;
            ctv_io_t io = {s_output_cap, s_tokens, s_estimate, s_classify, &h};
            out = json_bool(ctv_is_context_overflow_exception(json_get_str(a, "error", NULL),
                                                             json_obj_get(a, "history"),
                                                             json_obj_get(a, "last_prompt_tokens"), &io));
        } else {
            out = json_string("UNKNOWN_FUNC");
        }
        printf("{");
        emit_key("func", json_string(func));
        fputs(",", stdout);
        emit_key("out", out);
        for (size_t i = 0; i < json_object_size(in); i++) {
            const char *k = json_object_get_key_at(in, i);
            if (!k || !strcmp(k, "func") || !strcmp(k, "out")) continue;
            fputs(",", stdout);
            emit_key(k, json_copy(json_object_get_at(in, i)));
        }
        fputs("}\n", stdout);
        fflush(stdout);
        json_free(out);
        json_free(in);
    }
    return 0;
}
