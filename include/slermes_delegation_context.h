/* slermes_delegation_context.h
 *
 * Minimal public API for port_agent_delegation_context.c
 */

#ifndef SLERMES_DELEGATION_CONTEXT_H
#define SLERMES_DELEGATION_CONTEXT_H

#include <stdbool.h>

/* Enter a delegated-child execution context. Returns true on success. */
extern bool delegated_child_context_enter(void);

/* Exit a delegated-child execution context. */
extern void delegated_child_context_exit(void);

/* True while running for a delegate_task child. */
extern bool is_delegated_child_context(void);

/* True in this process or any subprocess spawned by a delegated child. */
extern bool is_delegated_child_process_context(void);

/* An explicit board= argument must still use dispatcher env pins when this
 * is an in-process delegate child, a spawned descendant carrying the marker,
 * or a dispatched worker with SLERMES_KANBAN_TASK set. */
extern bool explicit_board_intent_is_pinned(void);

/* True when kanban mutations at path are denied by the dispatcher fence. */
extern bool kanban_path_is_fenced(const char *path);

/* The board task this execution owns, or "" when not a dispatcher worker. */
extern const char *owned_kanban_task(void);

/* Board root this process's Kanban lineage lives under, or "1" when it
 * cannot be resolved. The _from variant accepts a seam for testing. */
extern const char *fenced_kanban_root_from(char *(*home_fn)(void));
extern const char *fenced_kanban_root(void);

/* Scrubbed env: removes SLERMES_KANBAN_* keys, adds lineage marker.
 * Caller frees the returned NULL-terminated array with scrub_kanban_env_free(). */
extern char **scrub_kanban_env(char **env);

/* Subprocess env helper. If not delegated, returns a shallow copy of env
 * (or NULL if env is NULL). If delegated, returns scrub_kanban_env(env). */
extern char **delegated_child_subprocess_env(char **env);

#endif /* SLERMES_DELEGATION_CONTEXT_H */
