/* gate: _make_request_fingerprint */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern void gw_apis_sha256_full(const unsigned char *data, size_t len, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_make_request_fingerprint");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[4096];
        {
            json_t *body = json_obj_get(fx, "body");
            json_t *keys = json_obj_get(fx, "keys");
            char repr[4096];
            repr[0] = '\0';
            strncat(repr, "{", sizeof(repr) - strlen(repr) - 1);
            if (keys && keys->type == JSON_ARRAY) {
                for (size_t i = 0; i < keys->c.count; i++) {
                    json_t *kv = keys->c.items[i];
                    if (!kv || kv->type != JSON_STRING) continue;
                    json_t *v = (body && body->type == JSON_OBJECT) ? json_obj_get(body, kv->str_val) : NULL;
                    if (i) strncat(repr, ", ", sizeof(repr) - strlen(repr) - 1);
                    strncat(repr, "'", sizeof(repr) - strlen(repr) - 1);
                    strncat(repr, kv->str_val, sizeof(repr) - strlen(repr) - 1);
                    strncat(repr, "': ", sizeof(repr) - strlen(repr) - 1);
                    if (!v || v->type == JSON_NULL) strncat(repr, "None", sizeof(repr) - strlen(repr) - 1);
                    else if (v->type == JSON_STRING) {
                        strncat(repr, "'", sizeof(repr) - strlen(repr) - 1);
                        strncat(repr, v->str_val, sizeof(repr) - strlen(repr) - 1);
                        strncat(repr, "'", sizeof(repr) - strlen(repr) - 1);
                    } else if (v->type == JSON_NUMBER) {
                        char nb[64];
                        if (v->num_val == (long long)v->num_val) snprintf(nb, sizeof(nb), "%lld", (long long)v->num_val);
                        else snprintf(nb, sizeof(nb), "%g", v->num_val);
                        strncat(repr, nb, sizeof(repr) - strlen(repr) - 1);
                    } else if (v->type == JSON_BOOL) strncat(repr, v->bool_val ? "True" : "False", sizeof(repr) - strlen(repr) - 1);
                    else strncat(repr, "other", sizeof(repr) - strlen(repr) - 1);
                }
            }
            strncat(repr, "}", sizeof(repr) - strlen(repr) - 1);
            gw_apis_sha256_full((const unsigned char *)repr, strlen(repr), pack, sizeof(pack));
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_make_request_fingerprint");
    }
    return 0;
}
