/* gate: _event_media_type_at */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_event_media_type_at(const char *event_json, int index, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_event_media_type_at");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        
        json_t *ev = json_object();
        json_t *mts = fx ? json_obj_get(fx, "media_types") : NULL;
        json_t *med = json_array();
        if (mts && mts->type == JSON_ARRAY) {
            for (size_t k = 0; k < mts->c.count; k++) {
                json_t *o = json_object();
                json_set(o, "mime_type", json_copy(mts->c.items[k]));
                json_append(med, o);
            }
        }
        json_set(ev, "media", med);
        json_t *mtv = fx ? json_obj_get(fx, "message_type") : NULL;
        if (mtv && mtv->type == JSON_STRING) json_set(ev, "message_type", json_copy(mtv));
        json_t *urls = fx ? json_obj_get(fx, "media_urls") : NULL;
        if (urls) json_set(ev, "media_urls", json_copy(urls));
        char *ev_json = json_dumps_default(ev);
        json_t *iv = fx ? json_obj_get(fx, "index") : NULL;
        int midx = iv && iv->type == JSON_NUMBER ? (int)iv->num_val : 0;

        char mtbuf[128];
        gw_event_media_type_at(ev_json, midx, mtbuf, sizeof(mtbuf));
        char pack[256];
        snprintf(pack, sizeof(pack), "%s", mtbuf);
        free(ev_json);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_event_media_type_at");
    }
    return 0;
}
