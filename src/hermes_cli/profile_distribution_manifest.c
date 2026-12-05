#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "hermes_json.h"
#include "yaml.h"

/* Port of hermes_cli/profile_distribution.py:read_manifest().
 *
 * Python: distribution.yaml in the profile dir, read with encoding="utf-8-sig", safe_load, then
 * DistributionManifest.from_dict -- which REQUIRES a mapping with a non-blank "name", rejects a
 * non-list env_requires / distribution_owned, defaults version to "0.1.0", strips distribution_owned
 * paths and drops empty ones, and to_dict() omits every optional field that is falsy.
 *
 * Returns malloc'd JSON text, or one of two literals:
 *   "null"  -- no distribution.yaml (the reference answers None)
 *   "error" -- unparseable YAML or a shape from_dict rejects (the reference raises DistributionError)
 *
 * env_requires items are echoed as raw mappings: EnvRequirement.from_dict is a separate unit and is
 * NOT ported here, so a manifest carrying them is out of this port's measured scope.
 */
static char *pd_str(const json_t *d, const char *k, const char *def) {
    const char *v = json_get_str(d, k, NULL);
    if (!v) return strdup(def ? def : "");
    return strdup(v);
}

char *hermes_cli_profile_distribution_read_manifest_json(const char *profile_dir) {
    if (!profile_dir || !*profile_dir) return strdup("null");
    char path[4096];
    snprintf(path, sizeof path, "%s/distribution.yaml", profile_dir);
    FILE *probe = fopen(path, "rb");
    if (!probe) return strdup("null");
    fclose(probe);

    char *err = NULL;
    yaml_doc_t *doc = yaml_parse_file(path, &err);
    free(err);
    if (!doc) return strdup("error");
    char *yjs = yaml_to_json_string(doc, "");
    yaml_free(doc);
    if (!yjs) return strdup("error");
    json_t *d = json_parse(yjs, NULL);
    free(yjs);
    if (!d || !json_is_object(d)) { if (d) json_free(d); return strdup("error"); }

    const char *nm = json_get_str(d, "name", NULL);
    char *name = nm ? strdup(nm) : NULL;
    if (name) {
        char *a = name; while (*a == ' ' || *a == '\t') a++;
        size_t L = strlen(a); while (L && (a[L-1] == ' ' || a[L-1] == '\t')) a[--L] = '\0';
        if (a != name) memmove(name, a, L + 1);
    }
    if (!name || !*name) { free(name); json_free(d); return strdup("error"); }

    json_t *er = json_obj_get(d, "env_requires");
    if (er && er->type != JSON_NULL && er->type != JSON_ARRAY) { free(name); json_free(d); return strdup("error"); }
    json_t *do_ = json_obj_get(d, "distribution_owned");
    if (do_ && do_->type != JSON_NULL && do_->type != JSON_ARRAY) { free(name); json_free(d); return strdup("error"); }

    json_t *out = json_object();
    json_set(out, "name", json_string(name));
    free(name);

    char *version = pd_str(d, "version", "");
    json_set(out, "version", json_string(*version ? version : "0.1.0"));
    free(version);

    static const char *OPTS[] = { "description", "hermes_requires", "author", "license" };
    for (size_t i = 0; i < sizeof OPTS / sizeof OPTS[0]; i++) {
        char *v = pd_str(d, OPTS[i], "");
        if (*v) json_set(out, OPTS[i], json_string(v));
        free(v);
    }
    json_t *envr = json_obj_get(d, "env_requires");
    if (envr && envr->type == JSON_ARRAY && envr->c.count > 0) {
        json_t *arr = json_array();
        for (size_t i = 0; i < envr->c.count; i++) json_append(arr, envr->c.items[i]);
        json_set(out, "env_requires", arr);
    }
    if (do_ && do_->type == JSON_ARRAY && do_->c.count > 0) {
        json_t *arr = json_array();
        for (size_t i = 0; i < do_->c.count; i++) {
            json_t *it = do_->c.items[i];
            if (it->type != JSON_STRING) continue;
            const char *s2 = it->str_val;
            while (*s2 == ' ') s2++;
            size_t L = strlen(s2);
            while (L && (s2[L-1] == ' ' || s2[L-1] == '/')) L--;
            if (!L) continue;
            char *one = (char *)malloc(L + 1);
            if (!one) continue;
            memcpy(one, s2, L); one[L] = '\0';
            json_append(arr, json_string(one));
            free(one);
        }
        if (arr->c.count > 0) json_set(out, "distribution_owned", arr); else json_free(arr);
    }
    char *source = pd_str(d, "source", "");
    if (*source) json_set(out, "source", json_string(source));
    free(source);
    char *inst = pd_str(d, "installed_at", "");
    if (*inst) json_set(out, "installed_at", json_string(inst));
    free(inst);

    json_free(d);
    char *res = json_serialize(out);
    json_free(out);
    return res ? res : strdup("error");
}
