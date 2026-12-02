/* hermes_cli/gateway_launcher_viability.c -- see include/gateway_launcher_viability.h.
 *
 * Faithful to hermes_cli/gateway_launcher_viability.py line for line; the branch order matters more
 * than the arithmetic here, because each branch is a different reason a service would restart-loop.
 */
#include "gateway_launcher_viability.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *glv_dup(const char *s)
{
    if (!s)
        return NULL;
    size_t n = strlen(s) + 1;
    char *out = malloc(n);
    if (out)
        memcpy(out, s, n);
    return out;
}

/* "%s/.hermes/bin/hermes" -- root / '.hermes' / 'bin' / 'hermes' as pathlib composes it. */
static char *glv_launcher_path(const char *root)
{
    size_t need = strlen(root ? root : "") + sizeof("/.hermes/bin/hermes");
    char *out = malloc(need);
    if (!out)
        return NULL;
    snprintf(out, need, "%s%s", root ? root : "", GLV_STORE_LAUNCHER_SUFFIX);
    return out;
}

static char *glv_facts_path(const char *state_dir)
{
    size_t need = strlen(state_dir ? state_dir : "") + sizeof("/facts.json");
    char *out = malloc(need);
    if (!out)
        return NULL;
    snprintf(out, need, "%s/facts.json", state_dir ? state_dir : "");
    return out;
}

glv_status glv_service_launcher_scope(const glv_deps_t *deps, bool system, const char *run_as_user,
                                      glv_scope_t *out, char **err)
{
    if (!deps || !out)
        return GLV_RAISE;
    memset(out, 0, sizeof(*out));
    if (err)
        *err = NULL;

    /* root, home, owner = gw.PROJECT_ROOT, gw.get_hermes_home(), None */
    out->root = glv_dup(deps->project_root ? deps->project_root() : "");
    out->home = glv_dup(deps->get_hermes_home ? deps->get_hermes_home() : "");
    out->has_owner = false;

    if (!system)
        return GLV_OK; /* a user service keeps this process's root and home */

    char *username = NULL, *group = NULL, *home_dir = NULL;
    int uid = 0;
    glv_status st = deps->system_service_identity
        ? deps->system_service_identity(run_as_user, &username, &group, &home_dir, &uid, err)
        : GLV_RAISE;
    free(group);
    if (st != GLV_OK) {
        free(username);
        free(home_dir);
        return GLV_RAISE;
    }

    /* root = Path(gw._remap_path_for_user(str(root), home_dir))
     * home = Path(gw._hermes_home_for_target_user(home_dir))
     * owner = (uid, username) */
    char *root2 = deps->remap_path_for_user ? deps->remap_path_for_user(out->root, home_dir) : NULL;
    char *home2 = deps->hermes_home_for_target_user ? deps->hermes_home_for_target_user(home_dir) : NULL;
    free(home_dir);
    if (root2) { free(out->root); out->root = root2; }
    if (home2) { free(out->home); out->home = home2; }
    out->has_owner = true;
    out->owner_uid = uid;
    out->owner_username = username;
    return GLV_OK;
}

void glv_scope_free(glv_scope_t *scope)
{
    if (!scope)
        return;
    free(scope->root);
    free(scope->home);
    free(scope->owner_username);
    memset(scope, 0, sizeof(*scope));
}

char *glv_launcher_activation_failure(const glv_deps_t *deps, const char *root)
{
    if (!deps)
        return glv_dup("no deps");

    /* An externally owned interpreter (Nix, developer venv) or a macOS app's own launcher keeps its
     * own packages. */
    if (!(deps->publishes_service_launcher && deps->publishes_service_launcher(root)))
        return NULL;

    char *venv = NULL, *exc = NULL;
    bool permission = false;
    glv_status st = deps->own_state_committed_venv
        ? deps->own_state_committed_venv(root, &venv, &permission, &exc)
        : GLV_RAISE;
    if (st == GLV_RAISE) {
        /* a sandboxed caller may not read installs/<key>; the service can */
        char *named = deps->named_install_state_dir ? deps->named_install_state_dir() : NULL;
        bool swallow = (named != NULL) && permission;
        free(named);
        if (swallow) {
            free(exc);
            return NULL;
        }
        /* a record that is not a readable file (a directory, bad JSON) fails the launcher too */
        return exc ? exc : glv_dup("unreadable install record");
    }
    free(exc);
    if (st == GLV_NONE || venv == NULL)
        return glv_dup("no dependency environment is committed for this install");

    /* activate_dependencies refuses a recorded generation without site-packages; only a sealed
     * payload's own environment (nothing recorded) may lack one and keep its interpreter's paths. */
    char *selected = deps->site_packages ? deps->site_packages(venv) : NULL;
    free(venv);
    if (!selected)
        return NULL;
    bool is_dir = deps->path_is_dir && deps->path_is_dir(selected);
    if (!is_dir) {
        char *state = deps->own_install_state_dir ? deps->own_install_state_dir(root) : NULL;
        char *facts = glv_facts_path(state);
        bool has_record = facts && deps->path_is_file && deps->path_is_file(facts);
        free(facts);
        free(state);
        if (has_record) {
            size_t need = strlen(selected) + sizeof("dependency environment has no site-packages: ");
            char *out = malloc(need);
            if (out)
                snprintf(out, need, "dependency environment has no site-packages: %s", selected);
            free(selected);
            return out;
        }
    }
    free(selected);
    return NULL;
}

bool glv_definition_launcher_failure(const glv_deps_t *deps, const char *definition, bool system,
                                     const char *run_as_user, char **out_root, char **out_reason)
{
    if (out_root)
        *out_root = NULL;
    if (out_reason)
        *out_reason = NULL;
    if (!deps || !definition)
        return false;

    /* an interpreter command or an app's own launcher: nothing PM must commit for it */
    if (!strstr(definition, GLV_STORE_LAUNCHER_SUFFIX))
        return false;

    glv_scope_t scope;
    char *err = NULL;
    if (glv_service_launcher_scope(deps, system, run_as_user, &scope, &err) != GLV_OK) {
        free(err);
        return false; /* the scope call raised; nothing was written, so nothing is refused */
    }

    /* health: allow HX016 -- the read-only PM lookup binds only the home, exactly as
     * _prepare_service_launcher does */
    void *token = deps->set_hermes_home_override ? deps->set_hermes_home_override(scope.home) : NULL;
    char *reason = glv_launcher_activation_failure(deps, scope.root);
    if (deps->reset_hermes_home_override)
        deps->reset_hermes_home_override(token);

    if (!reason) {
        glv_scope_free(&scope);
        return false;
    }
    if (out_root)
        *out_root = scope.root;
    else
        free(scope.root);
    free(scope.home);
    free(scope.owner_username);
    if (out_reason)
        *out_reason = reason;
    else
        free(reason);
    return true;
}

bool glv_refuse_unbootable_launcher_write(const glv_deps_t *deps, const char *definition, const char *kind,
                                          bool system, const char *run_as_user)
{
    char *root = NULL, *reason = NULL;
    if (!glv_definition_launcher_failure(deps, definition, system, run_as_user, &root, &reason))
        return false;

    char *launcher = glv_launcher_path(root);
    if (deps->print) {
        size_t need = strlen(kind ? kind : "") + strlen(launcher ? launcher : "") + strlen(reason ? reason : "") + 96;
        char *line = malloc(need);
        if (line) {
            snprintf(line, need,
                     "\xe2\x9c\x97 Not writing the gateway %s: its launcher %s would exit at start (%s).",
                     kind ? kind : "", launcher ? launcher : "", reason ? reason : "");
            deps->print(line);
            free(line);
        }
        deps->print("  The installed service definition, if any, is left unchanged.");
        deps->print("  Run `hermes pm repair` for this install, or rerun this command with the install's own "
                    "`hermes` (the one your service already runs), then retry.");
    }
    free(launcher);
    free(root);
    free(reason);
    return true;
}
