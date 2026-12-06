/* gate: _fallback_destination core -- pack provider|base|mode|model */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern void auxc_fallback_destination_from_entry_core(const json_t *entry, const char *client_base, const char *fb_model, const char *runtime_mode_seam, char *out, size_t out_sz);
extern void auxc_complete_fallback_destination_core(const char *provider, const char *base_url, const char *api_mode, const char *model, const char *runtime_mode_seam, char *out, size_t out_sz);
extern char *auxc_fallback_provider_from_label_core(const char *label);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_fallback_destination");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[4096];
        json_t *ev = fx ? json_obj_get(fx, "entry") : NULL;
        json_t *att = fx ? json_obj_get(fx, "attached") : NULL;
        if (att && att->type == JSON_OBJECT) {
            const char *ap = "---";
            (void)ap;
            const char *av2 = "";
            (void)av2;
            json_t *apv = json_obj_get(att, "provider");
            json_t *abu = json_obj_get(att, "base_url");
            json_t *aam = json_obj_get(att, "api_mode");
            json_t *amv = json_obj_get(att, "model");
            snprintf(pack, sizeof(pack), "%s|%s|%s|%s",
                apv && apv->type == JSON_STRING ? apv->str_val : "",
                abu && abu->type == JSON_STRING ? abu->str_val : "",
                aam && aam->type == JSON_STRING ? aam->str_val : "",
                amv && amv->type == JSON_STRING ? amv->str_val : "");
        } else if (ev && ev->type == JSON_OBJECT) {
            auxc_fallback_destination_from_entry_core(ev, (json_obj_get(fx, "client_base") && json_obj_get(fx, "client_base")->type == JSON_STRING ? json_obj_get(fx, "client_base")->str_val : NULL), (json_obj_get(fx, "fb_model") && json_obj_get(fx, "fb_model")->type == JSON_STRING ? json_obj_get(fx, "fb_model")->str_val : NULL), (json_obj_get(fx, "runtime_mode") && json_obj_get(fx, "runtime_mode")->type == JSON_STRING ? json_obj_get(fx, "runtime_mode")->str_val : NULL), pack, sizeof(pack));
        } else {
            char *prov_label = auxc_fallback_provider_from_label_core((json_obj_get(fx, "label") && json_obj_get(fx, "label")->type == JSON_STRING ? json_obj_get(fx, "label")->str_val : NULL));
            auxc_complete_fallback_destination_core(prov_label, (json_obj_get(fx, "client_base") && json_obj_get(fx, "client_base")->type == JSON_STRING ? json_obj_get(fx, "client_base")->str_val : NULL), NULL, (json_obj_get(fx, "fb_model") && json_obj_get(fx, "fb_model")->type == JSON_STRING ? json_obj_get(fx, "fb_model")->str_val : NULL), (json_obj_get(fx, "runtime_mode") && json_obj_get(fx, "runtime_mode")->type == JSON_STRING ? json_obj_get(fx, "runtime_mode")->str_val : NULL), pack, sizeof(pack));
            free(prov_label);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_fallback_destination");
    }
    return 0;
}
