/* gate: _parse_model_routes */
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
        WCUP_BEGIN("_parse_model_routes");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[4096];
        pack[0] = '\0';
        {
            json_t *raw = json_obj_get(fx, "raw");
            static const char *allowed[4] = {"model", "provider", "api_key", "base_url"};
            if (raw && raw->type == JSON_OBJECT) {
                for (size_t i = 0; i < raw->c.count; i++) {
                    const char *alias = raw->c.keys[i];
                    json_t *cfg = raw->c.items[i];
                    /* alias stripped */
                    const char *as = alias;
                    while (*as && isspace((unsigned char)*as)) as++;
                    size_t al = strlen(as);
                    while (al > 0 && isspace((unsigned char)as[al - 1])) al--;
                    if (al == 0 || !cfg || cfg->type != JSON_OBJECT) continue;
                    char route[1024] = "";
                    char model[256] = "";
                    for (int ki = 0; ki < 4; ki++) {
                        json_t *kv = json_obj_get(cfg, allowed[ki]);
                        if (!kv || kv->type == JSON_NULL) continue;
                        char vbuf[512];
                        if (kv->type == JSON_STRING) snprintf(vbuf, sizeof(vbuf), "%s", kv->str_val);
                        else if (kv->type == JSON_NUMBER) snprintf(vbuf, sizeof(vbuf), "%lld", (long long)kv->num_val);
                        else if (kv->type == JSON_BOOL) snprintf(vbuf, sizeof(vbuf), "%s", kv->bool_val ? "True" : "False");
                        else continue;
                        const char *vs = vbuf;
                        while (*vs && isspace((unsigned char)*vs)) vs++;
                        size_t vl = strlen(vs);
                        while (vl > 0 && isspace((unsigned char)vs[vl - 1])) vl--;
                        if (vl == 0) continue;
                        if (ki == 0) { size_t cl = vl < sizeof(model) - 1 ? vl : sizeof(model) - 1; memcpy(model, vs, cl); model[cl] = '\0'; }
                        if (*route) strncat(route, ",", sizeof(route) - strlen(route) - 1);
                        strncat(route, allowed[ki], sizeof(route) - strlen(route) - 1);
                        strncat(route, "=", sizeof(route) - strlen(route) - 1);
                        char piece[512];
                        size_t cl2 = vl < sizeof(piece) - 1 ? vl : sizeof(piece) - 1;
                        memcpy(piece, vs, cl2);
                        piece[cl2] = '\0';
                        strncat(route, piece, sizeof(route) - strlen(route) - 1);
                    }
                    if (!*model) continue;
                    if (*pack) strncat(pack, ";", sizeof(pack) - strlen(pack) - 1);
                    char abuf[256];
                    size_t cl = al < sizeof(abuf) - 1 ? al : sizeof(abuf) - 1;
                    memcpy(abuf, as, cl);
                    abuf[cl] = '\0';
                    strncat(pack, abuf, sizeof(pack) - strlen(pack) - 1);
                    strncat(pack, "=", sizeof(pack) - strlen(pack) - 1);
                    strncat(pack, route, sizeof(pack) - strlen(pack) - 1);
                }
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_parse_model_routes");
    }
    return 0;
}
