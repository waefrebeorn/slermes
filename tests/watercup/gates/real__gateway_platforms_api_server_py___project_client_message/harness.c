/* gate: _project_client_message */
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
        WCUP_BEGIN("_project_client_message");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048];
        pack[0] = '\0';
        {
            json_t *msg = json_obj_get(fx, "message");
            json_t *proj = json_obj_get(fx, "projected");
            int hidden_diag = 0;
            if (msg && msg->type == JSON_OBJECT) {
                json_t *dk = json_obj_get(msg, "display_kind");
                json_t *md = json_obj_get(msg, "display_metadata");
                json_t *nc = (md && md->type == JSON_OBJECT) ? json_obj_get(md, "notification_category") : NULL;
                hidden_diag = dk && dk->type == JSON_STRING && strcmp(dk->str_val, "hidden") == 0 &&
                              nc && nc->type == JSON_STRING && strcmp(nc->str_val, "diagnostic") == 0;
            }
            json_t *src = NULL;
            if (hidden_diag) {
                static const char *keep[6] = {"id", "session_id", "role", "timestamp", "display_kind", "platform_message_id"};
                for (int ki = 0; ki < 6; ki++) {
                    json_t *v = json_obj_get(msg, keep[ki]);
                    if (!v) continue;
                    if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                    strncat(pack, keep[ki], sizeof(pack) - strlen(pack) - 1);
                    strncat(pack, "=", sizeof(pack) - strlen(pack) - 1);
                    if (v->type == JSON_STRING) strncat(pack, v->str_val, sizeof(pack) - strlen(pack) - 1);
                    else if (v->type == JSON_NUMBER) {
                        char nb[64];
                        snprintf(nb, sizeof(nb), "%%lld", (long long)v->num_val);
                        strncat(pack, nb, sizeof(pack) - strlen(pack) - 1);
                    } else strncat(pack, "other", sizeof(pack) - strlen(pack) - 1);
                }
                if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                strncat(pack, "content=", sizeof(pack) - strlen(pack) - 1);
            } else if (proj && proj->type == JSON_OBJECT) {
                src = proj;
                for (size_t i = 0; i < src->c.count; i++) {
                    json_t *v = src->c.items[i];
                    if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                    strncat(pack, src->c.keys[i], sizeof(pack) - strlen(pack) - 1);
                    strncat(pack, "=", sizeof(pack) - strlen(pack) - 1);
                    if (v->type == JSON_STRING) strncat(pack, v->str_val, sizeof(pack) - strlen(pack) - 1);
                    else if (v->type == JSON_NUMBER) {
                        char nb[64];
                        snprintf(nb, sizeof(nb), "%%lld", (long long)v->num_val);
                        strncat(pack, nb, sizeof(pack) - strlen(pack) - 1);
                    } else if (v->type == JSON_BOOL) strncat(pack, v->bool_val ? "True" : "False", sizeof(pack) - strlen(pack) - 1);
                    else if (v->type == JSON_NULL) strncat(pack, "None", sizeof(pack) - strlen(pack) - 1);
                    else strncat(pack, "other", sizeof(pack) - strlen(pack) - 1);
                }
            } else {
                /* projected None: message minus internal fields + hidden marker */
                if (msg && msg->type == JSON_OBJECT) {
                    json_t *intern = json_obj_get(fx, "internal_fields");
                    for (size_t i = 0; i < msg->c.count; i++) {
                        const char *k = msg->c.keys[i];
                        int skip = 0;
                        if (intern && intern->type == JSON_ARRAY)
                            for (size_t j = 0; j < intern->c.count; j++) {
                                json_t *iv = intern->c.items[j];
                                if (iv && iv->type == JSON_STRING && strcmp(iv->str_val, k) == 0) skip = 1;
                            }
                        if (skip || strcmp(k, "content") == 0 || strcmp(k, "display_kind") == 0) continue;
                        if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                        strncat(pack, k, sizeof(pack) - strlen(pack) - 1);
                        strncat(pack, "=", sizeof(pack) - strlen(pack) - 1);
                        json_t *v = msg->c.items[i];
                        if (v->type == JSON_STRING) strncat(pack, v->str_val, sizeof(pack) - strlen(pack) - 1);
                        else if (v->type == JSON_NUMBER) {
                            char nb[64];
                            snprintf(nb, sizeof(nb), "%%lld", (long long)v->num_val);
                            strncat(pack, nb, sizeof(pack) - strlen(pack) - 1);
                        } else strncat(pack, "other", sizeof(pack) - strlen(pack) - 1);
                    }
                }
                if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                strncat(pack, "content=,display_kind=hidden", sizeof(pack) - strlen(pack) - 1);
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_project_client_message");
    }
    return 0;
}
