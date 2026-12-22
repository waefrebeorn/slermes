/*
 * noc_w18_pluginstra_7bc196.h -- public C API for the deterministic
 * update-dependency refusal message in slermes_cli/plugins_transaction.py
 * (wave18 gate w18_pluginstra_7bc196).
 */
#ifndef NOC_W18_PLUGINSTRA_7BC196_H
#define NOC_W18_PLUGINSTRA_7BC196_H

#include <stddef.h>
#include <stdbool.h>
#include "slermes_json.h"

#ifdef __cplusplus
extern "C" {
#endif

/* PoP: w18_pluginstra_7bc196_update_deps_message @ slermes_cli/plugins_transaction.py:_refresh_declared_dependencies
 * The non-interactive refusal text of _refresh_declared_dependencies:
 *   added = tuple(s for s in after.reqs if s not in before.reqs)
 *   if not added and not (after.installs_packages and not before.installs_packages):
 *       return None
 *   "The update declares new Python dependencies (" + (", ".join(added) or
 *   "in its pyproject.toml") + "); run `slermes plugins update {name}` in a
 *   terminal to review them."
 * Returns JSON null when there is no message, else a JSON string. Caller frees. */
/* needs_workspace_member is a BOUNDARY, not a rule to re-derive here (pm/plugin_declarations.py:914): it is False for
 * external plugins and for declarations with neither installs nor requirements, and otherwise depends on the base
 * environment, [tool.uv.sources] and build-system -- none of which this pure function can see. `*_external` is the one
 * input-side rule the reference applies directly; `unsatisfied_after` is the seam value of
 * unsatisfied_requirements(after) (NULL means "every after_req is unsatisfied", the fixture's default). */
json_t *w18_pluginstra_7bc196_update_deps_message(json_t *before_reqs, json_t *after_reqs,
                                                  bool before_installs, bool after_installs,
                                                  const char *target_name,
                                                  bool before_external, bool after_external,
                                                  json_t *unsatisfied_after);

#ifdef __cplusplus
}
#endif
#endif /* NOC_W18_PLUGINSTRA_7BC196_H */
