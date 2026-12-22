/*
 * banner.c — canonical C11 port of slermes_cli/banner.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_banner_u_skin_color @ slermes_cli/banner.py:_skin_color */
int slermes_cli_banner_u_skin_color(const char *arg) {
    /* Python: active skin color or fallback. Arg = "key\tfallback\tcolor". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *color = t2 ? t2 + 1 : "";
    if (color[0]) { printf("%s\n", color); return 0; }
    printf("%s\n", t1 ? t1 + 1 : "");
    return 0;
}

/* PoP: bn_display_toolset_name_json @ slermes_cli/banner.py:_display_toolset_name */
/* fx = {"toolset_name": str|null} */
char *bn_display_toolset_name_json(const json_t *fx) {
    const json_t *nv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "toolset_name") : NULL;
    const char *name = (nv && nv->type == JSON_STRING && nv->str_val) ? nv->str_val : "";
    if (!*name) return strdup("unknown");
    size_t len = strlen(name);
    const char *suffix = "_tools";
    size_t sl = strlen(suffix);
    if (len >= sl && strcmp(name + len - sl, suffix) == 0) {
        char *out = malloc(len - sl + 1);
        memcpy(out, name, len - sl);
        out[len - sl] = '\0';
        return out;
    }
    return strdup(name);
}
