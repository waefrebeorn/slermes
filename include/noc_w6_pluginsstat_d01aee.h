#ifndef NOC_W6_PLUGINSSTAT_D01AEE_H
#define NOC_W6_PLUGINSSTAT_D01AEE_H

struct json_t;

#ifdef __cplusplus
extern "C" {
#endif

/* PoP: w6_pluginsstat_enabled_from_config @ pm/plugins_state.py:_enabled_from_config
 * Returns the (entry, tree) selection plugins.enabled turns on, in config
 * order, as a JSON array of [name, tree-or-null] pairs: names are deduped by
 * dict.fromkeys over non-blank strings, and each name resolves to the installed
 * trees whose identity names it (`trees`, the `installed_trees(plugins_dir)`
 * seam) plus the dir it names by path (`path_trees`, the
 * `path_tree(plugins_dir, name, trees)` seam), keeping only trees
 * plugins.disabled does not name. An entry no tree answers to appears as
 * [name, null] unless plugins.disabled names the identity its name gives
 * (catalog alias first).  `trees` NULL means plugins_dir is None (no tree
 * lookup; `path_trees` is then ignored).
 * Caller frees. */
struct json_t *w6_pluginsstat_enabled_from_config(const struct json_t *config,
                                                 const struct json_t *trees,
                                                 const struct json_t *path_trees);

/* PoP: w6_pluginsstat_plugin_spellings_sorted @ pm/plugins_state.py:plugin_spellings
 * `dir_name` is the plugin directory name/path, `key` an optional selection
 * key, `manifest_name` the injected manifest `name:` value (NULL = none).
 * Returns the sorted set of spellings as a JSON array.  Caller frees. */
struct json_t *w6_pluginsstat_plugin_spellings_sorted(const char *dir_name,
                                                      const char *key,
                                                      const char *manifest_name);

#ifdef __cplusplus
}
#endif

#endif /* NOC_W6_PLUGINSSTAT_D01AEE_H */
