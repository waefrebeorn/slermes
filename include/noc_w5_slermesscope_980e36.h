#ifndef NOC_W5_SLERMESSCOPE_980E36_H
#define NOC_W5_SLERMESSCOPE_980E36_H

#include "slermes_json.h"

/* C port of the pure value-object validation and scope derivation of
 * slermes_scope.py. All exports are slermesscope_-prefixed.
 * Validation helpers return 1 (valid) / 0 (invalid). */

int slermesscope_principal_ok(json_t *v);   /* Principal.__post_init__ */
int slermesscope_system_ok(json_t *v);      /* System.__post_init__ */
int slermesscope_group_ok(json_t *v);       /* Group.__post_init__ */
int slermesscope_fence_ok(json_t *epoch, json_t *generation); /* Fence/_positive_int */
int slermesscope_is_local(const char *tenant); /* Scope.is_local */

/* Scope.home(): malloc'd agent path for a local scope, NULL (Python None) for
 * a hosted scope. Caller frees the returned string. */
char *slermesscope_home(const char *tenant, const char *agent);

#endif /* NOC_W5_SLERMESSCOPE_980E36_H */
