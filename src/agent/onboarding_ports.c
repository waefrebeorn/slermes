#include "json.h"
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
    return strdup("(tip) Found ~/.openclaw/ from a previous assistant — Slermes won't touch it.");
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
    /* Python:
     *     mode = _onboarding_section(config).get("profile_build")
     *     return "off" if isinstance(mode, str) and mode.strip().lower() == "off" else "ask"
     *
     * The port answered a vocabulary that no longer exists ("auto"/"manual"/"never") and searched for the
     * key anywhere in the text rather than under the onboarding section, so it answered "auto" where live
     * Python answers "ask" -- a constant divergence on every fixture.
     */
    if (!config_yaml || !*config_yaml) return strdup("ask");

    json_t *doc = json_parse(config_yaml, NULL);
    if (doc) {
        json_t *sect = json_object_get(doc, "onboarding");
        if (sect && sect->type == JSON_OBJECT) {
            json_t *mode = json_object_get(sect, "profile_build");
            if (mode && mode->type == JSON_STRING && mode->str_val) {
                const char *b = mode->str_val;
                while (*b == ' ' || *b == '\t' || *b == '\n' || *b == '\r' || *b == '\f' || *b == '\v') b++;
                const char *e = b + strlen(b);
                while (e > b && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\n' || e[-1] == '\r' ||
                                 e[-1] == '\f' || e[-1] == '\v')) e--;
                size_t n = (size_t)(e - b);
                if (n == 3 && (b[0] == 'o' || b[0] == 'O') && (b[1] == 'f' || b[1] == 'F') &&
                    (b[2] == 'f' || b[2] == 'F')) {
                    json_free(doc);
                    return strdup("off");
                }
            }
        } else if (doc->type == JSON_OBJECT) {
            /* no onboarding section: _onboarding_section() returns {} and .get() is None */
        }
        json_free(doc);
        return strdup("ask");
    }

    /* Not JSON text: the reference would receive a non-mapping and _onboarding_section returns {} ->
     * profile_build is None -> "ask". */
    return strdup("ask");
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
