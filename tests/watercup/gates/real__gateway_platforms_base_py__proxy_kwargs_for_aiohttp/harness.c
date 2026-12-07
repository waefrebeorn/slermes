/* gate: proxy_kwargs_for_aiohttp */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern const char *gw_proxy_kwargs_core(int has_url, int connector_present, int is_socks);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("proxy_kwargs_for_aiohttp");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        const char *rr = gw_proxy_kwargs_core((json_obj_get(fx, "has_url") && json_obj_get(fx, "has_url")->type == JSON_BOOL && json_obj_get(fx, "has_url")->bool_val ? 1 : 0), (json_obj_get(fx, "connector") && json_obj_get(fx, "connector")->type == JSON_BOOL && json_obj_get(fx, "connector")->bool_val ? 1 : 0), (json_obj_get(fx, "is_socks") && json_obj_get(fx, "is_socks")->type == JSON_BOOL && json_obj_get(fx, "is_socks")->bool_val ? 1 : 0));
        char pack[128];
        snprintf(pack, sizeof(pack), "%s", rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("proxy_kwargs_for_aiohttp");
    }
    return 0;
}
