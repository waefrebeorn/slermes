/* gate: _image_part_label */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern int gw_restart_pending_core(const char *marker_path);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_image_part_label");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[4096];
        {
            json_t *part = json_obj_get(fx, "part");
            const char *url = NULL;
            char urlbuf[2048] = "";
            if (part && part->type == JSON_OBJECT) {
                json_t *uv = json_obj_get(part, "image_url");
                if (uv && uv->type == JSON_OBJECT) {
                    json_t *inner = json_obj_get(uv, "url");
                    if (inner && inner->type == JSON_STRING) url = inner->str_val;
                    else if (inner && inner->type != JSON_NULL) {
                        if (inner->type == JSON_NUMBER) snprintf(urlbuf, sizeof(urlbuf), "%%lld", (long long)inner->num_val);
                        else if (inner->type == JSON_BOOL) snprintf(urlbuf, sizeof(urlbuf), "%%s", inner->bool_val ? "True" : "False");
                        url = urlbuf;
                    } else url = "";
                } else if (uv && uv->type == JSON_STRING) {
                    url = uv->str_val;
                } else {
                    json_t *u2 = json_obj_get(part, "url");
                    if (u2 && u2->type == JSON_STRING) url = u2->str_val;
                }
            }
            if (url && (!strncmp(url, "http://", 7) || !strncmp(url, "https://", 8)))
                snprintf(pack, sizeof(pack), "[image: %s]", url);
            else
                snprintf(pack, sizeof(pack), "[image]");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_image_part_label");
    }
    return 0;
}
