/*
 * plugins_transaction.c -- faithful C11 port of the non-interactive refusal
 * message in slermes_cli/plugins_transaction.py
 * (wave18 gate w18_pluginstra_7bc196).
 *
 * PoP: w18_pluginstra_7bc196_update_deps_message @ slermes_cli/plugins_transaction.py:_refresh_declared_dependencies
 *
 * The filesystem / PM admission half stays in Python. Only the pure
 * "added specs" computation and the refusal text are ported.
 */
#include "noc_w18_pluginstra_7bc196.h"

#include <stdlib.h>
#include <string.h>

static char *dupstr(const char *s)
{
    size_t n = strlen(s);
    char *p = (char *)malloc(n + 1);
    if (!p) return NULL;
    memcpy(p, s, n + 1);
    return p;
}

json_t *w18_pluginstra_7bc196_update_deps_message(json_t *before_reqs, json_t *after_reqs,
                                                  bool before_installs, bool after_installs,
                                                  const char *target_name,
                                                  bool before_external, bool after_external,
                                                  json_t *unsatisfied_after)
{
    /* added = tuple(spec for spec in unsatisfied_requirements(after) if spec not in before.install_requirements)
       plugins_transaction.py:80 -- the walk is over the UNSATISFIED set, which can be a strict subset of what the
       declaration lists. */
    json_t *src = json_is_array(unsatisfied_after) ? unsatisfied_after : after_reqs;
    size_t n = json_is_array(src) ? json_len(src) : 0;
    size_t bn = json_is_array(before_reqs) ? json_len(before_reqs) : 0;
    char **parts = (char **)calloc(n ? n : 1, sizeof(char *));
    if (!parts) return json_null();
    size_t cnt = 0;

    /* added = tuple(spec for spec in after if spec not in before) */
    for (size_t i = 0; i < n; i++) {
        json_t *v = json_get(src, i);
        const char *s = (v && json_is_string(v) && v->str_val) ? v->str_val : NULL;
        if (!s) continue;
        int found = 0;
        for (size_t j = 0; j < bn; j++) {
            json_t *b = json_get(before_reqs, j);
            if (b && json_is_string(b) && b->str_val && strcmp(b->str_val, s) == 0) {
                found = 1;
                break;
            }
        }
        if (!found) {
            char *d = dupstr(s);                    /* copy out of the json node */
            if (d) parts[cnt++] = d;
        }
    }

    /* The gate is TWO membership questions, not one transition edge (plugins_transaction.py:78-84):
         after_needs  = needs_workspace_member(after)
         if not after_needs: return                       # a plugin that needs no workspace member admits nothing
         before_needs = needs_workspace_member(before)
         added        = specs in after not in before
         if not added and before_needs: return            # nothing new to consent to
       The port modelled it as `after_installs && !before_installs`, so an update that ADDED specs to a declaration that
       needs no workspace member still produced the "declares new Python dependencies" consent wall, and the
       added-but-before-needed case was decided by the installs flag instead of by `added`. */
    /* needs_workspace_member -> assess_workspace_membership: False for external plugins and for declarations with
       neither installs nor requirements (`if declaration.external or (not declaration.installs_packages and not
       declaration.requirements): needs_member=False`, pm/plugin_declarations.py:914). A declaration that lists
       requirements but sets installs_packages=False still needs the member, so installs alone is not the question. */
    /* pm/plugin_declarations.py:914: `if declaration.external or (not declaration.installs_packages and not
       declaration.requirements): needs_member = False`. Both halves matter: an EXTERNAL plugin that lists
       requirements needs no member, so it admits no new dependency and must not raise the consent wall. */
    bool after_needs = !after_external && (after_installs || json_is_array(after_reqs) && json_len(after_reqs) > 0);
    bool before_needs = !before_external && (before_installs || (bn > 0));
    json_t *out;
    if (!after_needs) { out = json_null(); goto done; }
    if (cnt == 0 && before_needs) { out = json_null(); goto done; }

    static const char PREFIX[] = "The update declares new Python dependencies (";
    static const char MID[] = "); run `slermes plugins update ";
    static const char SUFFIX[] = "` in a terminal to review them.";
    static const char FALLBACK[] = "in its pyproject.toml";
    const char *inner = NULL;
    size_t inner_len = 0;
    char *joined = NULL;
    if (cnt > 0) {
        for (size_t i = 0; i < cnt; i++) inner_len += strlen(parts[i]);
        inner_len += (cnt - 1) * 2;                 /* ", " separators */
        joined = (char *)malloc(inner_len + 1);
        if (!joined) { out = json_null(); goto done; }
        char *p = joined;
        for (size_t i = 0; i < cnt; i++) {
            if (i) { memcpy(p, ", ", sizeof(", ") - 1); p += 2; }
            size_t l = strlen(parts[i]);
            memcpy(p, parts[i], l);
            p += l;
        }
        *p = '\0';                                  /* NUL at new length */
        inner = joined;
    } else {
        inner = FALLBACK;
        inner_len = strlen(FALLBACK);
    }

    const char *tn = target_name ? target_name : "";
    size_t total = strlen(PREFIX) + inner_len + strlen(MID)
                 + strlen(tn) + strlen(SUFFIX) + 1;
    char *buf = (char *)malloc(total);
    if (!buf) { free(joined); out = json_null(); goto done; }
    char *p = buf;
    memcpy(p, PREFIX, strlen(PREFIX)); p += strlen(PREFIX);
    memcpy(p, inner, inner_len); p += inner_len;
    memcpy(p, MID, strlen(MID)); p += strlen(MID);
    size_t tl = strlen(tn);
    memcpy(p, tn, tl); p += tl;
    memcpy(p, SUFFIX, strlen(SUFFIX)); p += strlen(SUFFIX);
    *p = '\0';
    out = json_string(buf);
    free(buf);
    free(joined);

done:
    for (size_t i = 0; i < cnt; i++) free(parts[i]);
    free(parts);
    return out;
}
