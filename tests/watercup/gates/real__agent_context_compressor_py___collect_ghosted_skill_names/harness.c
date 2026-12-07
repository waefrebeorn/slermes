/* gate: _collect_ghosted_skill_names */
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
static void gw_render_val(char *out, size_t out_size, const json_t *v) {
    if (!v || v->type == JSON_NULL) { snprintf(out, out_size, "%s", "None"); return; }
    if (v->type == JSON_STRING) { snprintf(out, out_size, "%s", v->str_val); return; }
    if (v->type == JSON_NUMBER) {
        if (v->num_val == (long long)v->num_val) snprintf(out, out_size, "%lld", (long long)v->num_val);
        else snprintf(out, out_size, "%g", v->num_val);
        return;
    }
    if (v->type == JSON_BOOL) { snprintf(out, out_size, "%s", v->bool_val ? "True" : "False"); return; }
    snprintf(out, out_size, "%s", "other");
}
static int gw_is_image_part(const json_t *part) {
    if (!part || part->type != JSON_OBJECT) return 0;
    json_t *tv = json_obj_get(part, "type");
    if (!tv || tv->type != JSON_STRING) return 0;
    return !strcmp(tv->str_val, "image_url") || !strcmp(tv->str_val, "input_image") || !strcmp(tv->str_val, "image");
}
static void gw_strip_into2(const char *s, char *buf, size_t n) {
    buf[0] = '\0';
    if (!s) return;
    while (*s && isspace((unsigned char)*s)) s++;
    size_t len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) len--;
    if (len >= n) len = n - 1;
    memcpy(buf, s, len);
    buf[len] = '\0';
}

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_collect_ghosted_skill_names");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[4096];
        pack[0] = '\0';
        {
            json_t *turns = json_obj_get(fx, "turns");
            char names[32][256];
            int nnames = 0;
            json_t *callmap = json_obj_get(fx, "call_id_to_skill");
            if (turns && turns->type == JSON_ARRAY) {
                for (size_t i = 0; i < turns->c.count; i++) {
                    json_t *m = turns->c.items[i];
                    if (!m || m->type != JSON_OBJECT) continue;
                    json_t *cv = json_obj_get(m, "content");
                    const char *text = (cv && cv->type == JSON_STRING) ? cv->str_val : "";
                    const char *needle = "reload with skill_view(name='";
                    size_t nl = strlen(needle);
                    const char *p = text;
                    while (p && (p = strstr(p, "[SKILL_PRUNED:")) != NULL) {
                        const char *close = strchr(p, ']');
                        const char *f = close ? strstr(p, needle) : NULL;
                        if (f && f < close) {
                            const char *ns = f + nl;
                            const char *ne = strchr(ns, '\'');
                            if (ne && ne < close && ne > ns) {
                                char nb[256];
                                size_t cl = ne - ns;
                                if (cl >= sizeof(nb)) cl = sizeof(nb) - 1;
                                memcpy(nb, ns, cl); nb[cl] = '\0';
                                if (nnames < 32) snprintf(names[nnames++], sizeof(names[0]), "%s", nb);
                            }
                        }
                        p = p + 1;
                    }
                    json_t *role = json_obj_get(m, "role");
                    const char *rs = (role && role->type == JSON_STRING) ? role->str_val : "";
                    if (strcmp(rs, "tool") == 0) {
                        json_t *tcid = json_obj_get(m, "tool_call_id");
                        const char *tcids = (tcid && tcid->type == JSON_STRING) ? tcid->str_val : "";
                        json_t *hit = (callmap && callmap->type == JSON_OBJECT && tcids) ? json_obj_get(callmap, tcids) : NULL;
                        if (hit && hit->type == JSON_STRING && *hit->str_val && nnames < 32)
                            snprintf(names[nnames++], sizeof(names[0]), "%s", hit->str_val);
                    }
                }
            }
            /* dedupe preserve order (LIVE dict.fromkeys tail assumed; verified by cup) */
            {
                char out[4096] = "";
                for (int i = 0; i < nnames; i++) {
                    int seen = 0;
                    for (int j = 0; j < i; j++) if (strcmp(names[j], names[i]) == 0) seen = 1;
                    if (seen) continue;
                    if (*out) strncat(out, ",", sizeof(out) - strlen(out) - 1);
                    strncat(out, names[i], sizeof(out) - strlen(out) - 1);
                }
                snprintf(pack, sizeof(pack), "%s", *out ? out : "none");
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_collect_ghosted_skill_names");
    }
    return 0;
}
