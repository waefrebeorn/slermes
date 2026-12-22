#ifndef NOC_WHTARGET_H
#define NOC_WHTARGET_H
#include "slermes_json.h"
/*
 * Public C API for the port of gateway/webhook_targets.py (gate whtarget).
 * All exported symbols carry the whtarget_ prefix.
 */
/*
 * PoP: whtarget_is_known_platform @ gateway/webhook_targets.py:is_known_platform
 * Builtin cross-platform delivery names. Plugin-registered platforms are
 * resolved by the caller (a pure C port cannot query the live plugin registry);
 * see notes. Unknown names return 0, matching the live function's failure path.
 */
int whtarget_is_known_platform(const char *name);

/* The two live lookups is_known_platform performs after the builtin set: the LEFT_CORE migration catalog and the plugin
 * platform registry. Both are seams (the catalog is derived at import; the registry is process state). */
typedef struct {
    int (*left_core_has)(const char *name, void *ud);
    int (*registry_is_registered)(const char *name, void *ud);
    void *ud;
} whtarget_io_t;

int whtarget_is_known_platform_ex(const char *name, const whtarget_io_t *io);
/*
 * PoP: whtarget_is_dispatchable_target @ gateway/webhook_targets.py:is_dispatchable_target
 * A saved route's deliver value that the gateway can send to.
 */
int whtarget_is_dispatchable_target(const json_t *target);
int whtarget_is_dispatchable_target_ex(const json_t *target, const whtarget_io_t *io);

#endif /* NOC_WHTARGET_H */
