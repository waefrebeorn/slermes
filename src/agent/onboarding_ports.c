/*
 * port_onboarding_remaining.c — Port of agent/onboarding.py hint surface.
 * Busy/tool-progress hints, openclaw residue detection, profile-build
 * mode, seen flags with real config persistence.
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include <unistd.h>
#include <sys/stat.h>
#include "port_utils_ports.h"

static char *lowerdup(const char *s) {
    if (!s) return NULL;
    char *d = strdup(s);
    if (!d) return NULL;
    for (char *p = d; *p; p++) *p = tolower((unsigned char)*p);
    return d;
}

/* PoP: obd_busy_input_hint_gateway @ agent/onboarding.py:busy_input_hint_gateway */
char *obd_busy_input_hint_gateway(const char *mode) {
    /* Python: first-time busy hint, gateway flavor. */
    if (!mode) return strdup("");
    return strdup("I'm busy — I'll respond shortly.");
}

/* PoP: obd_busy_input_hint_cli @ agent/onboarding.py:busy_input_hint_cli */
char *obd_busy_input_hint_cli(const char *mode) {
    /* Python: plain-text CLI hint. */
    if (!mode) return strdup("");
    return strdup("(still working…)");
}

/* PoP: obd_tool_progress_hint_gateway @ agent/onboarding.py:tool_progress_hint_gateway */
char *obd_tool_progress_hint_gateway(void) {
    return strdup("💡 First-time tip — that tool took a while and I'm streaming every step.");
}

/* PoP: obd_tool_progress_hint_cli @ agent/onboarding.py:tool_progress_hint_cli */
char *obd_tool_progress_hint_cli(void) {
    return strdup("(tip) That tool ran for a while. Use /verbose to cycle tool-progress display.");
}

/* PoP: obd_openclaw_residue_hint_cli @ agent/onboarding.py:openclaw_residue_hint_cli */
char *obd_openclaw_residue_hint_cli(void) {
    return strdup("(tip) Found ~/.openclaw/ from a previous assistant — Hermes won't touch it.");
}

/* PoP: obd_detect_openclaw_residue @ agent/onboarding.py:detect_openclaw_residue */
bool obd_detect_openclaw_residue(void) {
    /* Python: ~/.openclaw present in HOME — REAL. */
    const char *home = getenv("HOME");
    if (!home) return false;
    char *path = NULL;
    asprintf(&path, "%s/.openclaw", home);
    bool r = access(path, F_OK) == 0;
    free(path);
    return r;
}

/* PoP: obd_profile_build_mode @ agent/onboarding.py:profile_build_mode */
char *obd_profile_build_mode(const char *config_yaml) {
    /* Python: auto/manual/never. */
    if (!config_yaml) return strdup("auto");
    const char *p = strstr(config_yaml, "profile_build");
    if (!p) return strdup("auto");
    const char *colon = strchr(p, ':');
    if (!colon) return strdup("auto");
    const char *v = colon + 1;
    while (*v == ' ' || *v == '\t' || *v == '"') v++;
    char *l = lowerdup(v);
    if (!l) return strdup("auto");
    char *r = (strcmp(l, "manual") == 0 || strcmp(l, "never") == 0) ? strdup(l) : strdup("auto");
    free(l);
    return r;
}

char *obd_profile_build_directive(void) {
    /* Python: system-note directive for first message. */
    return strdup("[profile-build] Observe preferences and build my profile.");
}

/* PoP: obd_is_seen @ agent/onboarding.py:is_seen */
bool obd_is_seen(const char *config_yaml, const char *flag) {
    /* Python: onboarding.seen.<flag> present. */
    if (!config_yaml || !flag) return false;
    char needle[256];
    snprintf(needle, sizeof(needle), "seen.%s", flag);
    return strstr(config_yaml, needle) != NULL;
}

/* PoP: obd_mark_seen @ agent/onboarding.py:mark_seen */
int obd_mark_seen(const char *config_path, const char *flag) {
    /* Python: persist onboarding.seen.<flag>=True atomically; returns True on success
     * (even when the flag was already set) and False on ANY error -- never an error
     * code. The C used to return -1 on failure, which is TRUTHY in C and inverted the
     * reference contract; nothing in src/ called it, so the return is now 1/0. */
    if (!config_path || !flag) return 0;
    char *tmp = NULL;
    asprintf(&tmp, "%s.tmp.%ld", config_path, (long)getpid());
    FILE *w = fopen(tmp, "a");
    if (!w) { free(tmp); return 0; }
    fprintf(w, "\nonboarding:\n  seen:\n    %s: true\n", flag);
    fclose(w);
    int rc = util_rename_replace(tmp, config_path);
    if (rc != 0) unlink(tmp);
    free(tmp);
    return rc == 0 ? 1 : 0;
}

/* PoP: obd_is_seen_json @ agent/onboarding.py:is_seen */
/* config = {"onboarding": {"seen": {"<flag>": value}}}; Python bool() truthiness. */
bool obd_is_seen_json(const json_t *config, const char *flag) {
    if (!config || config->type != JSON_OBJECT || !flag) return false;
    const json_t *onb = json_obj_get(config, "onboarding");
    if (!onb || onb->type != JSON_OBJECT) return false;
    const json_t *seen = json_obj_get(onb, "seen");
    if (!seen || seen->type != JSON_OBJECT) return false;
    const json_t *v = json_obj_get(seen, flag);
    if (!v) return false;
    switch (v->type) {
    case JSON_NULL: return false;
    case JSON_BOOL: return v->bool_val;
    case JSON_NUMBER: return v->num_val != 0.0;
    case JSON_STRING: return v->str_val && v->str_val[0] != '\0';
    case JSON_ARRAY: case JSON_OBJECT: return v->c.count > 0;
    }
    return false;
}
