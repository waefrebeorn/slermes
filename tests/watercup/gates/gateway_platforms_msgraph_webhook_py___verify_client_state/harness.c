/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"


extern bool msgraph_verify_client_state(const char *provided, const char *expected);
static void run_one(const char *arg) {
    WCUP_BEGIN("msgraph_verify_client_state");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    /* _string_or_none: str(v).strip() or None — harness applies strip here */
    const json_t *nv = fx ? json_obj_get(fx, "notification") : NULL;
    const json_t *cv = nv && nv->type == JSON_OBJECT ? json_obj_get(nv, "clientState") : NULL;
    char pbuf[512];
    const char *provided = NULL;
    if (cv && cv->type == JSON_STRING && cv->str_val) {
        const unsigned char *q = (const unsigned char *)cv->str_val;
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
        size_t n = strlen((const char *)q);
        while (n > 0 && (q[n-1] == ' ' || q[n-1] == '\t' || q[n-1] == '\n' || q[n-1] == '\r')) n--;
        if (n >= sizeof(pbuf)) n = sizeof(pbuf) - 1;
        memcpy(pbuf, q, n);
        pbuf[n] = '\0';
        if (n > 0) provided = pbuf;
    } else if (cv && cv->type == JSON_NUMBER) {
        if (cv->num_val == (double)(long long)cv->num_val)
            snprintf(pbuf, sizeof(pbuf), "%lld", (long long)cv->num_val);
        else
            snprintf(pbuf, sizeof(pbuf), "%.15g", cv->num_val);
        provided = pbuf;
    }
    const json_t *ev = fx ? json_obj_get(fx, "expected") : NULL;
    const char *expected = (ev && ev->type == JSON_STRING) ? ev->str_val : NULL;
    bool r = msgraph_verify_client_state(provided, expected);
    WCUP_VALSTR(r ? "true" : "false");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("msgraph_verify_client_state");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
