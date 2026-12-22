/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"

static void py_dumps_into(const json_t *v, char *buf, size_t bufsz, size_t *pos);
static void py_append(char *buf, size_t bufsz, size_t *pos, const char *s) {
    size_t l = strlen(s);
    if (*pos + l >= bufsz) l = bufsz - *pos - 1;
    memcpy(buf + *pos, s, l);
    *pos += l;
    buf[*pos] = '\0';
}
static void py_dumps_into(const json_t *v, char *buf, size_t bufsz, size_t *pos) {
    if (!v || v->type == JSON_NULL) { py_append(buf, bufsz, pos, "null"); return; }
    if (v->type == JSON_BOOL) { py_append(buf, bufsz, pos, v->bool_val ? "true" : "false"); return; }
    if (v->type == JSON_NUMBER) {
        double x = v->num_val;
        char tmp[64];
        if (x == (double)(long long)x && x > -9.0e18 && x < 9.0e18) {
            snprintf(tmp, sizeof(tmp), "%lld", (long long)x);
        } else {
            int prec;
            for (prec = 15; prec <= 17; prec++) {
                snprintf(tmp, sizeof(tmp), "%.*g", prec, x);
                if (strtod(tmp, NULL) == x) break;
            }
        }
        py_append(buf, bufsz, pos, tmp);
        return;
    }
    if (v->type == JSON_STRING) {
        py_append(buf, bufsz, pos, "\"");
        for (const char *p = v->str_val ? v->str_val : ""; *p; p++) {
            char one[2] = {*p, '\0'};
            if (*p == '"' || *p == 92) py_append(buf, bufsz, pos, "\\");
            py_append(buf, bufsz, pos, one);
        }
        py_append(buf, bufsz, pos, "\"");
        return;
    }
    if (v->type == JSON_ARRAY) {
        py_append(buf, bufsz, pos, "[");
        for (size_t i = 0; i < v->c.count; i++) {
            if (i) py_append(buf, bufsz, pos, ", ");
            py_dumps_into(v->c.items[i], buf, bufsz, pos);
        }
        py_append(buf, bufsz, pos, "]");
        return;
    }
    if (v->type == JSON_OBJECT) {
        py_append(buf, bufsz, pos, "{");
        for (size_t i = 0; i < v->c.count; i++) {
            if (i) py_append(buf, bufsz, pos, ", ");
            json_t *ks = json_string(v->c.keys ? v->c.keys[i] : "");
            py_dumps_into(ks, buf, bufsz, pos);
            json_free(ks);
            py_append(buf, bufsz, pos, ": ");
            py_dumps_into(v->c.items[i], buf, bufsz, pos);
        }
        py_append(buf, bufsz, pos, "}");
        return;
    }
    py_append(buf, bufsz, pos, "null");
}
static char *py_dumps(const json_t *v) {
    char *buf = malloc(65536);
    size_t pos = 0;
    buf[0] = '\0';
    py_dumps_into(v, buf, 65536, &pos);
    return buf;
}


extern json_t *mt_slot_metrics_json(const json_t *fx);
static void run_one(const char *arg) {
    WCUP_BEGIN("mt_slot_metrics_json");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    json_t *r = mt_slot_metrics_json(fx);
    char *d = r ? py_dumps(r) : strdup("{}");
    WCUP_VALSTR(d ? d : "{}");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("mt_slot_metrics_json");
    free(d);
    json_free(r);
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
