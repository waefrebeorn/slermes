/*
 * webhook_targets.c — faithful C11 port of upstream Slermes
 * gateway/webhook_targets.py (gate whtarget).
 * PoP: whtarget_is_known_platform @ gateway/webhook_targets.py:is_known_platform
 * PoP: whtarget_is_dispatchable_target @ gateway/webhook_targets.py:is_dispatchable_target
 */
#include "noc_whtarget.h"
#include "slermes_json.h"
#include <string.h>

/* BUILTIN_DELIVER_PLATFORMS (frozenset) — order immaterial. */
static const char *const BUILTIN[] = {
    "telegram", "discord", "slack", "signal", "sms", "whatsapp", "matrix", "mattermost",
    "email", "bluebubbles", "qqbot", NULL
};

static int in_set(const char *name, const char *const *set) {
    size_t i;
    if (!name) return 0;
    for (i = 0; set[i]; i++) {
        if (!strcmp(name, set[i])) return 1;
    }
    return 0;
}

int whtarget_is_known_platform_ex(const char *name, const whtarget_io_t *io) {
    if (!name) return 0;
    if (in_set(name, BUILTIN)) return 1;
    /* `from slermes_cli.left_core_migration import LEFT_CORE; any(f.platform == name for f in LEFT_CORE)`: a route saved
       while core shipped a platform stays loaded, so a platform that LEFT core is still a known target. The port skipped
       this branch entirely, so such a route read as "unknown platform" and its sends were refused. */
    if (io && io->left_core_has && io->left_core_has(name, io->ud)) return 1;
    /* `with suppress(Exception): return platform_registry.is_registered(name)` -- an unresolvable registry is False. */
    if (io && io->registry_is_registered && io->registry_is_registered(name, io->ud)) return 1;
    return 0;
}

int whtarget_is_known_platform(const char *name) {
    return whtarget_is_known_platform_ex(name, NULL);
}

int whtarget_is_dispatchable_target_ex(const json_t *target, const whtarget_io_t *io) {
    const char *s;
    /* isinstance(target, str) — hand-edited non-strings are not dispatchable. */
    if (!target || target->type != JSON_STRING) return 0;
    s = target->str_val;
    if (!s) return 0;
    if (!strcmp(s, "log") || !strcmp(s, "github_comment")) return 1; /* _NON_PLATFORM_TARGETS */
    return whtarget_is_known_platform_ex(s, io);
}

int whtarget_is_dispatchable_target(const json_t *target) {
    return whtarget_is_dispatchable_target_ex(target, NULL);
}
