/*
 * plugins_state.c — faithful C11 port of the pure helpers in upstream Slermes
 * pm/plugins_state.py (gate w6_pluginsstat_d01aee).
 *
 * PoP: w6_pluginsstat_enabled_from_config    @ pm/plugins_state.py:_enabled_from_config
 * PoP: w6_pluginsstat_plugin_spellings_sorted @ pm/plugins_state.py:plugin_spellings
 *
 * `_enabled_from_config` answers `(entry, tree)` PAIRS: every plugins.enabled
 * entry (in config order, deduped by dict.fromkeys over non-blank str names) is
 * resolved to the installed trees discovery loads for it (`installed_trees`,
 * kept when `name in identity`), the dir it names by path in plugins_dir
 * (`path_tree`), and each tree is kept unless `plugins.disabled` names that
 * tree's identity (`plugin_listed`). An entry no tree answers to is a bundled
 * plugin: it is appended as `(name, None)` unless `plugins.disabled` names the
 * identity `plugin_identity(legacy_plugin_alias(name) or name, name)`. A tree
 * already emitted is never emitted twice.
 *
 * PLUGINS-DIR SEAM. `installed_trees` walks the filesystem and `path_tree`
 * stats candidate dirs and compares inodes, so both enter as explicit
 * fixture-driven seams — the shape this module already uses for its other
 * filesystem touches:
 *   trees       NULL  => plugins_dir is None (no tree lookup, `path_tree` not
 *                        consulted; every entry falls back to (name, None)).
 *               array => `installed_trees(plugins_dir)` as [[tree_path,
 *                        [identity, ...]], ...] in the live dict's order.
 *   path_trees  object mapping an entry name -> [tree_path, [identity, ...]]
 *               for the `path_tree(plugins_dir, name, trees)` result, or JSON
 *               null / absent for None. Consulted only when `trees` is
 *               non-NULL (plugins_dir is given), exactly as the live code does.
 * `installing` is not modelled: the live signature defaults it to None and the
 * one branch it opens (an unpublished in-flight install) moves no ports here.
 *
 * The live `plugin_identity`/`plugin_listed` rules and the LEFT_CORE rows their
 * legacy aliases come from (`left_core_migration.legacy_plugin_alias` /
 * `legacy_plugin_keys`) are pure table lookups; they are carried as the table
 * below, in the live table's row order.
 *
 * The manifest read inside plugin_spellings is injected as an explicit
 * `manifest_name` seam.
 */
#include "noc_w6_pluginsstat_d01aee.h"
#include "slermes_json.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static json_t *member(const json_t *o, const char *k) {
    return (o && o->type == JSON_OBJECT) ? json_obj_get(o, k) : NULL;
}

/* Python `str` truthiness after .strip(): an empty or all-blank name names
 * nothing. The fixture domain is ASCII, so isspace() is str.strip()'s
 * membership test here. */
static int has_content(const char *s) {
    if (!s) return 0;
    for (; *s; s++) if (!isspace((unsigned char)*s)) return 1;
    return 0;
}

/* ── slermes_cli.left_core_migration rows that carry a bundled key ──────────
 * (plugin, plugin_key, plugin_names) of every LEFT_CORE row with a
 * `plugin_key`: legacy_plugin_alias() maps a core-era key or manifest name to
 * its catalog plugin, legacy_plugin_keys() is its inverse. */
typedef struct {
    const char *plugin;
    const char *plugin_key;
    const char *const *names;
    size_t n_names;
} ps_alias_row;

#define PS_ROW(plugin, key) {plugin, key, NULL, 0}
static const char *const PS_YUANBAO_NAMES[] = {"yuanbao-platform"};
static const char *const PS_DINGTALK_NAMES[] = {"dingtalk-platform"};
static const char *const PS_WECOM_NAMES[] = {"wecom-platform"};
static const char *const PS_WEIXIN_NAMES[] = {"weixin-platform"};
static const char *const PS_QQBOT_NAMES[] = {"qqbot-platform"};
static const char *const PS_FEISHU_NAMES[] = {"feishu-platform"};

static const ps_alias_row PS_ROWS[] = {
    PS_ROW("langfuse", "observability/langfuse"),
    PS_ROW("google-meet", "google_meet"),
    PS_ROW("teams-pipeline", "teams_pipeline"),
    {"yuanbao", "platforms/yuanbao", PS_YUANBAO_NAMES, 1},
    {"dingtalk", "platforms/dingtalk", PS_DINGTALK_NAMES, 1},
    {"wecom", "platforms/wecom", PS_WECOM_NAMES, 1},
    {"wecom", "platforms/wecom", PS_WECOM_NAMES, 1}, /* two rows share the plugin */
    {"weixin", "platforms/weixin", PS_WEIXIN_NAMES, 1},
    {"qqbot", "platforms/qqbot", PS_QQBOT_NAMES, 1},
    {"feishu", "platforms/feishu", PS_FEISHU_NAMES, 1},
};
#define PS_N_ROWS (sizeof(PS_ROWS) / sizeof(PS_ROWS[0]))

/* left_core_migration.legacy_plugin_alias: the catalog plugin a bundled key
 * that left core now names, else "". */
static const char *ps_legacy_alias(const char *name) {
    for (size_t i = 0; i < PS_N_ROWS; i++) {
        const ps_alias_row *r = &PS_ROWS[i];
        if (!r->plugin_key[0]) continue;
        if (!strcmp(name, r->plugin_key)) return r->plugin;
        for (size_t j = 0; j < r->n_names; j++)
            if (!strcmp(name, r->names[j])) return r->plugin;
    }
    return "";
}

/* plugin_identity.py:plugin_identity — the (small) set of entry spellings a
 * plugin answers to: its registry key, its manifest name (default: the key)
 * and every bundled key that now names the catalog plugin `key`. Blank
 * spellings name nothing. */
#define PS_MAX_IDENT 8
typedef struct { const char *v[PS_MAX_IDENT]; size_t n; } ps_ident;

static void ps_ident_add(ps_ident *id, const char *s) {
    if (!has_content(s)) return;
    for (size_t i = 0; i < id->n; i++) if (!strcmp(id->v[i], s)) return;
    if (id->n < PS_MAX_IDENT) id->v[id->n++] = s;
}

static void ps_identity(const char *key, const char *name, ps_ident *id) {
    id->n = 0;
    const char *k = key ? key : "";
    ps_ident_add(id, k);
    ps_ident_add(id, (name && name[0]) ? name : k);
    for (size_t i = 0; i < PS_N_ROWS; i++) {
        const ps_alias_row *r = &PS_ROWS[i];
        if (!r->plugin_key[0] || strcmp(r->plugin, k) != 0) continue;
        ps_ident_add(id, r->plugin_key);
        for (size_t j = 0; j < r->n_names; j++) ps_ident_add(id, r->names[j]);
    }
}

/* `name in identity` for a seam-supplied identity (an array of strings). */
static int ps_name_in(const json_t *ids, const char *name) {
    if (!ids || ids->type != JSON_ARRAY || !name) return 0;
    for (size_t i = 0; i < ids->c.count; i++) {
        json_t *d = ids->c.items[i];
        if (d && d->type == JSON_STRING && d->str_val && !strcmp(d->str_val, name))
            return 1;
    }
    return 0;
}

/* plugin_identity.py:plugin_listed — does a plugins.disabled value name the
 * plugin with this identity? A value that is not a list (null, a string, a
 * number) names nothing; only string entries can. */
static int ps_listed_ids(const json_t *disabled, const json_t *ids) {
    if (!disabled || disabled->type != JSON_ARRAY) return 0;
    for (size_t i = 0; i < disabled->c.count; i++) {
        json_t *e = disabled->c.items[i];
        if (!e || e->type != JSON_STRING || !e->str_val) continue;
        if (ps_name_in(ids, e->str_val)) return 1;
    }
    return 0;
}

static int ps_listed_ident(const json_t *disabled, const ps_ident *id) {
    if (!disabled || disabled->type != JSON_ARRAY) return 0;
    for (size_t i = 0; i < disabled->c.count; i++) {
        json_t *e = disabled->c.items[i];
        if (!e || e->type != JSON_STRING || !e->str_val) continue;
        for (size_t j = 0; j < id->n; j++)
            if (!strcmp(e->str_val, id->v[j])) return 1;
    }
    return 0;
}

/* (entry, tree) — a JSON pair, tree null for a bundled plugin. */
static json_t *ps_pair(const char *name, const char *tree) {
    json_t *p = json_array();
    json_append(p, json_string(name));
    json_append(p, tree ? json_string(tree) : json_null());
    return p;
}

typedef struct { const char *path; const json_t *ids; } ps_hit;

static void ps_hits_push(ps_hit **hits, size_t *n, size_t *cap,
                         const char *path, const json_t *ids) {
    if (*n == *cap) {
        *cap *= 2;
        *hits = realloc(*hits, *cap * sizeof **hits);
    }
    (*hits)[*n].path = path;
    (*hits)[*n].ids = ids;
    (*n)++;
}

static int ps_tree_used(const char **used, size_t n_used, const char *path) {
    for (size_t i = 0; i < n_used; i++) if (!strcmp(used[i], path)) return 1;
    return 0;
}

json_t *w6_pluginsstat_enabled_from_config(const json_t *config,
                                           const json_t *trees,
                                           const json_t *path_trees) {
    json_t *out = json_array();
    json_t *pc = member(config, "plugins");
    if (!pc || pc->type != JSON_OBJECT) return out;
    json_t *enabled = member(pc, "enabled");
    if (!enabled || enabled->type != JSON_ARRAY) return out;
    int any = 0;
    for (size_t i = 0; i < enabled->c.count; i++) {
        json_t *n = enabled->c.items[i];
        if (n && n->type == JSON_STRING && has_content(n->str_val)) { any = 1; break; }
    }
    if (!any) return out; /* nothing selected: no folder needs reading */
    json_t *disabled = member(pc, "disabled");
    int has_dir = (trees != NULL);

    /* dict.fromkeys(n for n in enabled if isinstance(n, str) and n.strip()) */
    size_t cap_names = 8, n_names = 0;
    const char **names = malloc(cap_names * sizeof *names);
    for (size_t i = 0; i < enabled->c.count; i++) {
        json_t *n = enabled->c.items[i];
        if (!n || n->type != JSON_STRING || !has_content(n->str_val)) continue;
        int dup = 0;
        for (size_t j = 0; j < n_names; j++) if (!strcmp(names[j], n->str_val)) { dup = 1; break; }
        if (dup) continue;
        if (n_names == cap_names) {
            cap_names *= 2;
            names = realloc(names, cap_names * sizeof *names);
        }
        names[n_names++] = n->str_val;
    }

    size_t cap_used = 8, n_used = 0;
    const char **used = malloc(cap_used * sizeof *used);

    for (size_t k = 0; k < n_names; k++) {
        const char *name = names[k];
        size_t cap_hits = 8, n_hits = 0;
        ps_hit *hits = malloc(cap_hits * sizeof *hits);

        /* hits = [(tree, identity) for tree, identity in trees.items()
         *                                                if name in identity] */
        if (trees && trees->type == JSON_ARRAY) {
            for (size_t i = 0; i < trees->c.count; i++) {
                json_t *entry = trees->c.items[i];
                if (!entry || entry->type != JSON_ARRAY || entry->c.count < 2) continue;
                json_t *tp = entry->c.items[0], *ids = entry->c.items[1];
                if (!tp || tp->type != JSON_STRING || !tp->str_val) continue;
                if (!ps_name_in(ids, name)) continue;
                ps_hits_push(&hits, &n_hits, &cap_hits, tp->str_val, ids);
            }
        }
        /* by_path = path_tree(plugins_dir, name, trees) if plugins_dir is not None */
        if (has_dir && path_trees && path_trees->type == JSON_OBJECT) {
            json_t *v = json_obj_get(path_trees, name);
            if (v && v->type == JSON_ARRAY && v->c.count >= 2) {
                json_t *tp = v->c.items[0], *ids = v->c.items[1];
                if (tp && tp->type == JSON_STRING && tp->str_val && ids && ids->type == JSON_ARRAY)
                    ps_hits_push(&hits, &n_hits, &cap_hits, tp->str_val, ids);
            }
        }

        if (!n_hits) {
            /* A bundled plugin: the caller resolves the dir, judged by the
             * identity its name gives (the catalog alias first). */
            const char *alias = ps_legacy_alias(name);
            const char *key = alias[0] ? alias : name;
            ps_ident id;
            ps_identity(key, name, &id);
            if (!ps_listed_ident(disabled, &id))
                json_append(out, ps_pair(name, NULL));
            free(hits);
            continue;
        }
        for (size_t h = 0; h < n_hits; h++) {
            if (ps_listed_ids(disabled, hits[h].ids)) continue;
            if (ps_tree_used(used, n_used, hits[h].path)) continue;
            json_append(out, ps_pair(name, hits[h].path));
            if (n_used == cap_used) {
                cap_used *= 2;
                used = realloc(used, cap_used * sizeof *used);
            }
            used[n_used++] = hits[h].path;
        }
        free(hits);
    }

    free(names);
    free(used);
    return out;
}

static int cmp_str(const void *a, const void *b) {
    const char *sa = *(const char *const *)a;
    const char *sb = *(const char *const *)b;
    return strcmp(sa, sb);
}

/* Last path segment, treating both '/' and '\' as separators (WindowsPath.name). */
static const char *path_leaf(const char *p) {
    if (!p) return "";
    const char *best = p;
    for (const char *q = p; *q; q++)
        if (*q == '/' || *q == '\\') best = q + 1;
    return best;
}

json_t *w6_pluginsstat_plugin_spellings_sorted(const char *dir_name,
                                               const char *key,
                                               const char *manifest_name) {
    const char *buf[8];
    size_t n = 0;
    const char *leaf = path_leaf(dir_name);
    if (leaf && *leaf) buf[n++] = leaf;
    if (key && *key) {
        buf[n++] = key;
        const char *slash = strrchr(key, '/');
        buf[n++] = slash ? slash + 1 : key; /* key.rsplit("/", 1)[-1] */
    }
    if (manifest_name && *manifest_name) buf[n++] = manifest_name;

    /* dedupe */
    size_t u = 0;
    for (size_t i = 0; i < n; i++) {
        int seen = 0;
        for (size_t j = 0; j < u; j++) if (!strcmp(buf[i], buf[j])) { seen = 1; break; }
        if (!seen) buf[u++] = buf[i];
    }
    qsort(buf, u, sizeof(buf[0]), cmp_str);

    json_t *out = json_array();
    for (size_t i = 0; i < u; i++) json_append(out, json_string(buf[i]));
    return out;
}
