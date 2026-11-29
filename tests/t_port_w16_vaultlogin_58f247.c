/* t_port_w16_vaultlogin_58f247.c — JSON-lines harness for vault_login_classifier.c */
#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_w16_vaultlogin_58f247.h"

/* The oracle ACCEPTS UNCLASSIFIED CONTROLS and classifies them before selecting:
 *     cl = [x for x in (classify_login_control(c) for c in ctrls) if x]
 * The harness skipped that step and handed raw controls straight to select_*, which filters on a "token" field
 * those controls do not carry -- so the C returned an empty fill and the harness "found" a divergence that was
 * entirely the measuring device's. Python truthiness of a classified control == "it got a token".
 */
static json_t *classify_login_array(const json_t *controls) {
    json_t *out = json_array();
    if (!controls || controls->type != JSON_ARRAY) return out;
    for (size_t i = 0; i < json_len(controls); i++) {
        json_t *c = w16_vaultlogin_58f247_classify_login(json_get(controls, i));
        if (c && c->type == JSON_OBJECT) {
            json_t *tok = json_obj_get(c, "token");
            if (tok && tok->type == JSON_STRING && tok->str_val && tok->str_val[0]) json_append(out, c);
            else json_free(c);
        } else if (c) json_free(c);
    }
    return out;
}

static json_t *classify_checkout_array(const json_t *controls) {
    json_t *out = json_array();
    if (!controls || controls->type != JSON_ARRAY) return out;
    for (size_t i = 0; i < json_len(controls); i++) {
        json_t *c = w16_vaultlogin_58f247_classify_checkout(json_get(controls, i));
        if (c && c->type == JSON_OBJECT) {
            json_t *tok = json_obj_get(c, "token");
            if (tok && tok->type == JSON_STRING && tok->str_val && tok->str_val[0]) json_append(out, c);
            else json_free(c);
        } else if (c) json_free(c);
    }
    return out;
}



static void emit_key(const char *key, json_t *v) {
    char *s = v ? json_dumps(v, 0) : NULL;
    printf("\"%s\":", key);
    if (s) { fputs(s, stdout); free(s); }
    else fputs("null", stdout);
}

int main(void) {
    char line[32768];
    setvbuf(stdout, NULL, _IOFBF, 1u << 20);
    while (fgets(line, sizeof(line), stdin)) {
        json_t *in, *out;
        const char *func;
        if (!strchr(line, '{')) continue;
        in = json_parse(line, NULL);
        if (!in) continue;
        func = json_get_str(in, "func", "");
        if (!strcmp(func, "classify_login")) {
            out = w16_vaultlogin_58f247_classify_login(json_obj_get(in, "control"));
        } else if (!strcmp(func, "classify_checkout")) {
            out = w16_vaultlogin_58f247_classify_checkout(json_obj_get(in, "control"));
        } else if (!strcmp(func, "classify_otp")) {
            out = w16_vaultlogin_58f247_classify_otp(json_obj_get(in, "controls"));
    
    } else if (!strcmp(func, "select_password")) {
            {
                json_t *cl = classify_login_array(json_obj_get(in, "controls"));
                out = w16_vaultlogin_58f247_select_password(cl, json_get_str(in, "password", ""));
                json_free(cl);
            }
        } else if (!strcmp(func, "select_checkout")) {
            {
                json_t *cl = classify_checkout_array(json_obj_get(in, "controls"));
                out = w16_vaultlogin_58f247_select_checkout(cl, json_obj_get(in, "secret"), json_obj_get(in, "map"));
                json_free(cl);
            }
        } else if (!strcmp(func, "build_otp_fills")) {
            out = w16_vaultlogin_58f247_build_otp_fills(json_obj_get(in, "controls"),
                                                        json_get_str(in, "code", ""));
        } else {
            out = json_null();
        }
        printf("{");
        emit_key("func", json_string(func));
        fputs(",", stdout);
        emit_key("out", out);
        for (size_t i = 0; i < json_object_size(in); ++i) {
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
