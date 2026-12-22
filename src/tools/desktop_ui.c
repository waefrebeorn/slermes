/*
 * desktop_ui.c — canonical C11 port of tools/desktop_ui.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: tools_desktop_ui_set_emitter @ tools/desktop_ui.py:set_emitter */
int tools_desktop_ui_set_emitter(const char *arg) {
    /* Python: global _emit; _emit = fn — install (or clear) the renderer
     * event sink. The C port stores the emitter token; NULL/empty clears. */
    static char g_desktop_ui_emitter[512] = {0};
    if (arg && *arg) snprintf(g_desktop_ui_emitter, sizeof(g_desktop_ui_emitter), "%s", arg);
    else g_desktop_ui_emitter[0] = '\0';
    printf("emitter %s\n", g_desktop_ui_emitter[0] ? "set" : "cleared");
    return 0;
}

/* ── Fixture-shaped desktop-ui port (batch 42) ─────────────────────── */

/* PoP: dui42_user_enabled_json @ tools/desktop_ui.py:user_enabled */
/* fx = {"setting": str, "default": bool, "config": {...}|null, "raises": bool} → "true"/"false" */
bool dui42_user_enabled_json(const json_t *fx) {
    bool dflt = false;
    const json_t *dv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "default") : NULL;
    if (dv && dv->type == JSON_BOOL) dflt = dv->bool_val;
    const json_t *rv = fx ? json_obj_get(fx, "raises") : NULL;
    if (rv && rv->type == JSON_BOOL && rv->bool_val) return dflt;
    const json_t *cfg = fx ? json_obj_get(fx, "config") : NULL;
    const json_t *display = cfg && cfg->type == JSON_OBJECT ? json_obj_get(cfg, "display") : NULL;
    if (!display || display->type != JSON_OBJECT) return dflt;
    const char *setting = "";
    const json_t *sv = json_obj_get(fx, "setting");
    if (sv && sv->type == JSON_STRING && sv->str_val) setting = sv->str_val;
    const json_t *val = json_obj_get(display, setting);
    if (!val) return dflt;
    if (val->type == JSON_BOOL) return val->bool_val;
    if (val->type == JSON_NUMBER) return val->num_val != 0;
    if (val->type == JSON_STRING) return val->str_val && val->str_val[0] != '\0';
    if (val->type == JSON_NULL) return false;
    return true;
}
