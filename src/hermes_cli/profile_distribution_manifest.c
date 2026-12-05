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
/* Python str(x) for a scalar, then `data.get(key) or default`: falsy values ("" 0 0.0 False None)
 * fall back to the default, everything else is stringified. json_get_str() alone is wrong here --
 * it returns NULL for a number, while Python would produce "3" or "True". */
static char *pd_scalar_str(const json_t *v) {
    if (!v) return NULL;
    switch (v->type) {
    case JSON_NULL: return NULL;
    case JSON_BOOL: return strdup(v->bool_val ? "True" : "False");
    case JSON_NUMBER: {
        char b[64];
        double d = v->num_val;
        if (d == (double)(long long)d) snprintf(b, sizeof b, "%lld", (long long)d);
        else { char fb[40]; json_float_repr(d, fb, sizeof fb); snprintf(b, sizeof b, "%s", fb); }
        return strdup(b);
    }
    case JSON_STRING: return strdup(v->str_val ? v->str_val : "");
    default: return NULL;     /* a list/dict is not stringified by _str's contract in practice */
    }
}

static char *pd_get_str(const json_t *d, const char *k, const char *def) {
    char *v = pd_scalar_str(json_obj_get(d, k));
    if (!v || !*v) { free(v); return strdup(def ? def : ""); }
    return v;
}

/* EnvRequirement.from_dict: mapping, non-blank name, description default "", required bool(True),
 * default kept RAW (may be None). to_dict emits description always, required only when False,
 * default only when not None. */
static json_t *pd_env_entry(json_t *e) {
    if (!e || e->type != JSON_OBJECT) return NULL;
    char *nm = pd_get_str(e, "name", "");
    char *a = nm; while (*a == ' ' || *a == '\t') a++;
    size_t L = strlen(a); while (L && (a[L-1] == ' ' || a[L-1] == '\t')) a[--L] = '\0';
    if (a != nm) memmove(nm, a, L + 1);
    if (!*nm) { free(nm); return NULL; }
    json_t *o = json_object();
    json_set(o, "name", json_string(nm));
    free(nm);
    char *desc = pd_get_str(e, "description", "");
    json_set(o, "description", json_string(desc));
    free(desc);
    json_t *req = json_obj_get(e, "required");
    int required = 1;
    if (req) required = (req->type == JSON_BOOL) ? (req->bool_val ? 1 : 0) : (req->type == JSON_NULL ? 0 : 1);
    if (!required) json_set(o, "required", json_bool(false));
    json_t *dflt = json_obj_get(e, "default");
    if (dflt && dflt->type != JSON_NULL) json_set(o, "default", dflt);
    return o;
}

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
        for (size_t i = 0; i < envr->c.count; i++) {
            json_t *one = pd_env_entry(envr->c.items[i]);
            if (!one) { json_free(arr); free(name); json_free(out); json_free(d); return strdup("error"); }
            json_append(arr, one);
        }
        json_set(out, "env_requires", arr);
    }
    if (do_ && do_->type == JSON_ARRAY && do_->c.count > 0) {
        json_t *arr = json_array();
        for (size_t i = 0; i < do_->c.count; i++) {
            json_t *it = do_->c.items[i];
            if (it->type != JSON_STRING) continue;
            const char *s2 = it->str_val;
            /* Python: str(p).strip().strip("/") -- whitespace first, then EVERY leading and
             * trailing slash. Stripping only trailing slashes left "/a" where the reference
             * answers "a". */
            while (*s2 == ' ' || *s2 == '\t') s2++;
            size_t L = strlen(s2);
            while (L && (s2[L-1] == ' ' || s2[L-1] == '\t')) L--;
            size_t lead = 0;
            while (lead < L && s2[lead] == '/') lead++;
            s2 += lead; L -= lead;
            while (L && s2[L-1] == '/') L--;
            while (L && (s2[L-1] == ' ' || s2[L-1] == '\t')) L--;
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
