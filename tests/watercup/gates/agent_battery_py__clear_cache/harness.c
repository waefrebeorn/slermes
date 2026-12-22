/* gate: agent_battery read/cache (FN baked per gate via KIND).
 * Fixture: {"calls":[{"raw":{...},"use_cache":bool,"now":t,
 * "clear":bool}, ...]} -> render last status fields. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"
#include "battery.h"

extern battery_status_t *battery_read_cached_raw(bool use_cache, const json_t *raw,
                                                 double now_mono);
extern void battery_cache_clear_raw(void);

static void render_status(const battery_status_t *s, char *buf, size_t bufsz) {
    int pct = 0;
    bool has_pct = battery_status_percent(s, &pct);
    bool plugged = false;
    bool has_plug = battery_status_plugged(s, &plugged);
    char pbuf[32], lbuf[16];
    if (has_pct) snprintf(pbuf, sizeof(pbuf), "%d", pct);
    else snprintf(pbuf, sizeof(pbuf), "null");
    if (has_plug) snprintf(lbuf, sizeof(lbuf), "%s", plugged ? "true" : "false");
    else snprintf(lbuf, sizeof(lbuf), "null");
    snprintf(buf, bufsz, "%s|%s|%s",
             battery_status_available(s) ? "true" : "false", pbuf, lbuf);
}

static void run_one(const char *arg) {
    WCUP_BEGIN("battery_read_cached_raw");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    battery_cache_clear_raw();
    char pack[256];
    pack[0] = '\0';
    const json_t *calls = fx ? json_obj_get(fx, "calls") : NULL;
    if (calls && calls->type == JSON_ARRAY) {
        for (size_t i = 0; i < calls->c.count; i++) {
            json_t *call = calls->c.items[i];
            const json_t *cl = json_obj_get(call, "clear");
            if (cl && cl->type == JSON_BOOL && cl->bool_val)
                battery_cache_clear_raw();
            const json_t *uc = json_obj_get(call, "use_cache");
            int use_cache = (!uc || uc->type != JSON_BOOL || uc->bool_val) ? 1 : 0;
            const json_t *nv = json_obj_get(call, "now");
            double now = (nv && nv->type == JSON_NUMBER) ? nv->num_val : 0.0;
            const json_t *raw = json_obj_get(call, "raw");
            battery_status_t *s = battery_read_cached_raw(use_cache ? true : false, raw, now);
            render_status(s, pack, sizeof(pack));
            battery_status_free(s);
        }
    }
    WCUP_VALSTR(pack);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("battery_read_cached_raw");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
