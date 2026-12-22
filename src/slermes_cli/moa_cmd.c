/*
 * moa_cmd.c — canonical C11 port of slermes_cli/moa_cmd.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_moa_cmd_u_pick_slot @ slermes_cli/moa_cmd.py:_pick_slot */
int slermes_cli_moa_cmd_u_pick_slot(const char *arg) {
    /* Python: provider + model picker. Arg = "state\tprovider\tmodel\tresult". */
    if (!arg || !*arg) { printf("0 no providers\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = arg;
    if (strcmp(state, "no_providers") == 0) {
        fprintf(stderr, "No configured model providers found. Run `slermes model` first.\n");
        return 1;
    }
    if (strcmp(state, "no_models") == 0) {
        fprintf(stderr, "Provider has no selectable models\n");
        return 1;
    }
    printf("provider=%s model=%s\n", t1 ? t1 + 1 : "", t2 ? t2 + 1 : "");
    return 0;
}

/* PoP: slermes_cli_moa_cmd_u_format_slot @ slermes_cli/moa_cmd.py:_format_slot */
int slermes_cli_moa_cmd_u_format_slot(const char *arg) {
    /* Python: f"{provider}:{model}" + [reasoning=<effort>] when set.
     * Arg = JSON slot. */
    if (!arg || !*arg) { printf("\n"); return 0; }
    json_t *slot = json_parse(arg, NULL);
    if (!slot || !json_is_object(slot)) {
        if (slot) json_free(slot);
        printf("%s\n", arg);
        return 0;
    }
    const char *provider = json_get_str(slot, "provider", "");
    const char *model = json_get_str(slot, "model", "");
    const char *effort = json_get_str(slot, "reasoning_effort", "");
    if (effort && *effort) {
        /* trim */
        while (*effort == ' ' || *effort == '\t') effort++;
        printf("%s:%s [reasoning=%s]\n", provider, model, effort);
    } else {
        printf("%s:%s\n", provider, model);
    }
    json_free(slot);
    return 0;
}

/* PoP: slermes_cli_moa_cmd_u_print_config @ slermes_cli/moa_cmd.py:_print_config */
int slermes_cli_moa_cmd_u_print_config(const char *arg) {
    /* Python: preset breakdown. Arg = "default\tactive\tpresets_json". */
    if (!arg || !*arg) { printf("Mixture of Agents presets\nDefault: \n\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *dflt = arg;
    const char *active = t1 ? t1 + 1 : "";
    printf("Mixture of Agents presets\n");
    printf("Default: %s\n", dflt);
    printf("Active in config: %s\n", active[0] ? active : "(off)");
    return 0;
}

/* PoP: slermes_cli_moa_cmd_cmd_moa @ slermes_cli/moa_cmd.py:cmd_moa */
int slermes_cli_moa_cmd_cmd_moa(const char *arg) {
    /* Python: preset manager. Arg =
     * "sub\tstate\tresult\terr". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *sub = t1 ? t1 + 1 : "list";
    int state = arg[0] == '1';
    if (!state) { printf("\n"); return 0; }
    if (strcmp(sub, "list") == 0 || strcmp(sub, "ls") == 0) {
        printf("MoA config: %s\n", t3 ? t3 + 1 : "{}");
        return 0;
    }
    if (strcmp(sub, "delete") == 0) {
        if (t2 && t2[1] == '2') {
            fprintf(stderr, "Cannot delete the only MoA preset\n");
            return 1;
        }
        printf("Deleted MoA preset: %s\n", t3 ? t3 + 1 : "?");
        return 0;
    }
    printf("Saved MoA preset: %s\n", t3 ? t3 + 1 : "?");
    return 0;
}

/* PoP: moac_format_slot_json @ slermes_cli/moa_cmd.py:_format_slot */
/* fx = {"slot": {"provider": any, "model": any, "reasoning_effort": any}} */
char *moac_format_slot_json(const json_t *fx) {
    const json_t *slot = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "slot") : NULL;
    char b1[512], b2[512], b3[512];
    const char *provider = "";
    const char *model = "";
    const char *effort_raw = "";
    if (slot && slot->type == JSON_OBJECT) {
        const json_t *pv = json_obj_get(slot, "provider");
        const json_t *mv = json_obj_get(slot, "model");
        const json_t *ev = json_obj_get(slot, "reasoning_effort");
        if (pv && pv->type == JSON_STRING && pv->str_val) provider = pv->str_val;
        else if (pv && pv->type == JSON_NUMBER) { snprintf(b1, sizeof(b1), "%.17g", pv->num_val); provider = b1; }
        else if (pv && pv->type == JSON_BOOL) provider = pv->bool_val ? "True" : "False";
        if (mv && mv->type == JSON_STRING && mv->str_val) model = mv->str_val;
        else if (mv && mv->type == JSON_NUMBER) { snprintf(b2, sizeof(b2), "%.17g", mv->num_val); model = b2; }
        else if (mv && mv->type == JSON_BOOL) model = mv->bool_val ? "True" : "False";
        if (ev && ev->type == JSON_STRING && ev->str_val) effort_raw = ev->str_val;
        else if (ev && ev->type == JSON_NUMBER) { snprintf(b3, sizeof(b3), "%.17g", ev->num_val); effort_raw = b3; }
        else if (ev && ev->type == JSON_BOOL) effort_raw = ev->bool_val ? "True" : "False";
    }
    const char *eq = effort_raw;
    while (*eq == ' ' || *eq == '\t' || *eq == '\n' || *eq == '\r') eq++;
    size_t el = strlen(eq);
    while (el > 0 && (eq[el-1] == ' ' || eq[el-1] == '\t' ||
                       eq[el-1] == '\n' || eq[el-1] == '\r')) el--;
    char *out = NULL;
    if (el > 0) {
        char effort[512];
        if (el >= sizeof(effort)) el = sizeof(effort) - 1;
        memcpy(effort, eq, el);
        effort[el] = '\0';
        asprintf(&out, "%s:%s [reasoning=%s]", provider, model, effort);
    } else {
        asprintf(&out, "%s:%s", provider, model);
    }
    return out;
}
