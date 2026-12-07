/* gate: _content_length_for_budget */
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
        WCUP_BEGIN("_content_length_for_budget");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        {
            json_t *c = json_obj_get(fx, "content");
            long long total = 0;
            if (!c || c->type == JSON_NULL) {
                total = 0;
            } else if (c->type == JSON_STRING) {
                long long n = 0;
                for (const unsigned char *p = (const unsigned char *)c->str_val; *p; p++)
                    if ((*p & 0xC0) != 0x80) n++;
                total = n;
            } else if (c->type == JSON_ARRAY) {
                long long img_chars = (long long)(json_obj_get(fx, "image_chars") && json_obj_get(fx, "image_chars")->type == JSON_NUMBER ? json_obj_get(fx, "image_chars")->num_val : 0.0);
                for (size_t i = 0; i < c->c.count; i++) {
                    json_t *part = c->c.items[i];
                    if (part && part->type == JSON_OBJECT) {
                        json_t *tv = json_obj_get(part, "type");
                        const char *pt = (tv && tv->type == JSON_STRING) ? tv->str_val : "";
                        if (!strcmp(pt, "image_url") || !strcmp(pt, "input_image") || !strcmp(pt, "image")) {
                            total += img_chars;
                        } else {
                            json_t *tx = json_obj_get(part, "text");
                            if (tx && tx->type == JSON_STRING) {
                                for (const unsigned char *p = (const unsigned char *)tx->str_val; *p; p++)
                                    if ((*p & 0xC0) != 0x80) total++;
                            }
                        }
                    } else if (part && part->type == JSON_STRING) {
                        for (const unsigned char *p = (const unsigned char *)part->str_val; *p; p++)
                            if ((*p & 0xC0) != 0x80) total++;
                    } else if (part) {
                        total += 4;
                    }
                }
            } else {
                total = 0;
            }
            snprintf(pack, sizeof(pack), "%lld", total);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_content_length_for_budget");
    }
    return 0;
}
