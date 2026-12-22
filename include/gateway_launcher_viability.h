/* slermes_cli/gateway_launcher_viability.h -- whether a gateway service definition's launcher can start.
 *
 * Port of slermes_cli/gateway_launcher_viability.py. A store-Python install runs its service through
 * <root>/.slermes/bin/slermes, which boots PM's bare interpreter and then
 * pm.environments.activate_dependencies. With no dependency environment committed for that root the
 * launcher exits 1 ("no dependency environment is committed for this install") and the supervisor's
 * restart policy turns that into an endless restart loop while the gateway never runs (#146481).
 *
 * The Python module reaches into five other modules (gateway, _launchers, pm.environments,
 * slermes_constants, pathlib); every one of those is a vtable entry here so the decision can be
 * measured without standing up an install.
 */
#ifndef SLERMES_GATEWAY_LAUNCHER_VIABILITY_H
#define SLERMES_GATEWAY_LAUNCHER_VIABILITY_H

#include <stdbool.h>
#include <stddef.h>

/* What `installation_command` names when a definition runs the store launcher (POSIX writers only). */
#define GLV_STORE_LAUNCHER_SUFFIX "/.slermes/bin/slermes"

/* Outcome of a call that can raise in Python. */
typedef enum {
    GLV_OK = 0,      /* returned a value */
    GLV_NONE = 1,    /* returned None */
    GLV_RAISE = 2    /* raised; err carries str(exc) */
} glv_status;

typedef struct {
    /* slermes_cli.gateway */
    const char *(*project_root)(void);
    const char *(*get_slermes_home)(void);
    /* gw._system_service_identity(run_as_user) -> (username, group, home_dir, uid) */
    glv_status (*system_service_identity)(const char *run_as_user, char **username, char **group,
                                          char **home_dir, int *uid, char **err);
    /* gw._remap_path_for_user(str(root), home_dir) */
    char *(*remap_path_for_user)(const char *root, const char *home_dir);
    /* gw._slermes_home_for_target_user(home_dir) */
    char *(*slermes_home_for_target_user)(const char *home_dir);

    /* slermes_cli._launchers.publishes_service_launcher(root) */
    bool (*publishes_service_launcher)(const char *root);

    /* pm.environments */
    glv_status (*own_state_committed_venv)(const char *root, char **venv, bool *cause_is_permission_error,
                                           char **err);
    /* named_install_state_dir() -> NULL when unset */
    char *(*named_install_state_dir)(void);
    /* own_install_state_dir(root) */
    char *(*own_install_state_dir)(const char *root);
    /* site_packages(environment) */
    char *(*site_packages)(const char *environment);

    /* pathlib probes; the harness answers them so a case can describe its filesystem. */
    bool (*path_is_dir)(const char *path);
    bool (*path_is_file)(const char *path);

    /* slermes_constants.set_slermes_home_override / reset_slermes_home_override */
    void *(*set_slermes_home_override)(const char *home);
    void (*reset_slermes_home_override)(void *token);

    /* print(...) -- three lines of guidance go here. */
    void (*print)(const char *line);
} glv_deps_t;

typedef struct {
    char *root;         /* code root the launcher is published for */
    char *home;         /* SLERMES_HOME the launcher selects */
    bool  has_owner;
    int   owner_uid;
    char *owner_username;
} glv_scope_t;

/* service_launcher_scope(*, system=False, run_as_user=None). Returns GLV_OK / GLV_RAISE. */
glv_status glv_service_launcher_scope(const glv_deps_t *deps, bool system, const char *run_as_user,
                                      glv_scope_t *out, char **err);

/* launcher_activation_failure(root) -> NULL when the launcher would start. */
char *glv_launcher_activation_failure(const glv_deps_t *deps, const char *root);

/* definition_launcher_failure(definition, ...) -> true when it returns (root, reason). */
bool glv_definition_launcher_failure(const glv_deps_t *deps, const char *definition, bool system,
                                     const char *run_as_user, char **out_root, char **out_reason);

/* refuse_unbootable_launcher_write(definition, kind, ...) -> true when it refused. */
bool glv_refuse_unbootable_launcher_write(const glv_deps_t *deps, const char *definition, const char *kind,
                                          bool system, const char *run_as_user);

/* Frees a scope's strings. */
void glv_scope_free(glv_scope_t *scope);

#endif /* SLERMES_GATEWAY_LAUNCHER_VIABILITY_H */
