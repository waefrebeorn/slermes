#!/usr/bin/env python3
"""Generate tests/fixtures/w6_pluginsstat_d01aee.jsonl — the case table for the
pm/plugins_state.py port (gate w6_pluginsstat_d01aee).

Every case is INPUT only (`t_port_w6_pluginsstat_d01aee.c` computes `out`; the
bake writes it back). Domains:

- func "enabled": `config` is the parsed config dict (Python object shapes:
  a section that is not a mapping, `enabled` that is not a list, non-str and
  blank entries inside it, `disabled` that is not a list).
  `trees` models `installed_trees(plugins_dir)`: [[tree_path, [identity…]], …]
  in the live dict's order, or ABSENT for plugins_dir=None. `path_trees` models
  `path_tree(plugins_dir, name, trees)` keyed by entry name: [tree_path,
  [identity…]] or null. Both are the filesystem seams; the identity rules
  (`plugin_identity`, `plugin_listed`, the LEFT_CORE legacy aliases) run LIVE
  on both sides.

- func "spellings": `dir_name`/`key` feed plugin_spellings; `manifest_name` is
  the injected manifest `name:` seam (null = no readable manifest).

Run: python tests/gen_w6_pluginsstat_d01aee_cases.py
"""
import json
import os

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "fixtures", "w6_pluginsstat_d01aee.jsonl")

CASES = []


def enabled(config, trees=None, path_trees=None):
    c = {"func": "enabled", "config": config}
    if trees is not None:
        c["trees"] = trees
    if path_trees is not None:
        c["path_trees"] = path_trees
    CASES.append(c)


def spellings(dir_name, key=None, manifest_name=None):
    CASES.append({"func": "spellings", "dir_name": dir_name, "key": key,
                  "manifest_name": manifest_name})


# ── shape: no selection, not-a-list, non-str and blank entries ───────────────
enabled({})
enabled({"plugins": {}})
enabled({"plugins": {"enabled": "not-a-list"}})
enabled({"plugins": {"enabled": None}})
enabled({"plugins": {"enabled": []}})
enabled({"plugins": ["not-a-mapping"]})
enabled({"plugins": {"enabled": [None, 5, True, "", "   ", "\t"]}})
enabled({"plugins": {"enabled": ["", "a", None, 5, True, "b"], "disabled": None}})
enabled({"plugins": {"enabled": ["  spaced  ", "spaced"]}})

# ── order + dict.fromkeys dedupe ─────────────────────────────────────────────
enabled({"plugins": {"enabled": ["a", "b"], "disabled": []}})
enabled({"plugins": {"enabled": ["a", "a", "b", "a"], "disabled": []}})
enabled({"plugins": {"enabled": ["b", "a", "c"], "disabled": ["zzz"]}})

# ── plugins.disabled must name the IDENTITY, not a bare leaf ────────────────
enabled({"plugins": {"enabled": ["a", "b", "c"], "disabled": ["b"]}})
enabled({"plugins": {"enabled": ["ns/a", "ns/b", "plain"], "disabled": ["a"]}})
enabled({"plugins": {"enabled": ["p/q", "p", "q"], "disabled": ["p/q"]}})
enabled({"plugins": {"enabled": ["x", "y"], "disabled": "x"}})
enabled({"plugins": {"enabled": ["x", "y"], "disabled": [7, None, True, "y"]}})

# ── the manifest-less fallback judges the identity its NAME gives,
#    catalog alias first (left_core_migration.legacy_plugin_alias) ───────────
enabled({"plugins": {"enabled": ["langfuse"], "disabled": ["observability/langfuse"]}})
enabled({"plugins": {"enabled": ["observability/langfuse"], "disabled": ["langfuse"]}})
enabled({"plugins": {"enabled": ["observability/langfuse"]}})
enabled({"plugins": {"enabled": ["google_meet"], "disabled": ["google-meet"]}})
enabled({"plugins": {"enabled": ["google_meet"]}})
enabled({"plugins": {"enabled": ["teams_pipeline"], "disabled": ["teams-pipeline"]}})
enabled({"plugins": {"enabled": ["yuanbao-platform"], "disabled": ["platforms/yuanbao"]}})
enabled({"plugins": {"enabled": ["yuanbao"], "disabled": ["yuanbao-platform"]}})
enabled({"plugins": {"enabled": ["weixin"], "disabled": ["weixin-platform"]}})
enabled({"plugins": {"enabled": ["platforms/qqbot"], "disabled": ["qqbot"]}})
enabled({"plugins": {"enabled": ["feishu"], "disabled": ["platforms/feishu", "other"]}})
enabled({"plugins": {"enabled": ["dingtalk"], "disabled": ["dingtalk-platform"]}})
enabled({"plugins": {"enabled": ["wecom"], "disabled": ["wecom-callback"]}})
enabled({"plugins": {"enabled": ["spotify"], "disabled": ["homeassistant"]}})
enabled({"plugins": {"enabled": ["langfuse", "spotify"], "disabled": ["langfuse"]}})

# ── installed trees: hits by `name in identity`, config order, one tree once ─
enabled({"plugins": {"enabled": ["a", "b"]}},
        trees=[["/pl/tools/a", ["a"]], ["/pl/tools/b", ["b", "b-alias"]]])
enabled({"plugins": {"enabled": ["b-alias", "a"]}},
        trees=[["/pl/tools/a", ["a"]], ["/pl/tools/b", ["b", "b-alias"]]])
enabled({"plugins": {"enabled": ["bundled"]}},
        trees=[["/pl/tools/a", ["a"]]])
enabled({"plugins": {"enabled": ["a"], "disabled": ["fork"]}},
        trees=[["/pl/tools/a", ["a", "fork"]]])
enabled({"plugins": {"enabled": ["a"], "disabled": ["zzz"]}},
        trees=[["/pl/tools/a", ["a", "fork"]]])
enabled({"plugins": {"enabled": ["x", "y"]}},
        trees=[["/pl/tools/both", ["x", "y"]]])
enabled({"plugins": {"enabled": ["a"]}},
        trees=[["/pl/one", ["a"]], ["/pl/two", ["a"]]])
enabled({"plugins": {"enabled": ["b", "a"]}},
        trees=[["/pl/a", ["a"]], ["/pl/b", ["b"]]], path_trees={})
enabled({"plugins": {"enabled": ["a"], "disabled": ["observability/langfuse"]}},
        trees=[["/pl/x", ["observability/langfuse"]]])
enabled({"plugins": {"enabled": []}}, trees=[])
enabled({"plugins": {"enabled": ["only-fallback"]}}, trees=[])

# ── path_tree: a dir discovery loads no plugin from (manifest-less/staged) ───
enabled({"plugins": {"enabled": ["m"]}},
        trees=[], path_trees={"m": ["/pl/m", ["m"]]})
enabled({"plugins": {"enabled": ["m"]}},
        trees=[], path_trees={"m": None})
enabled({"plugins": {"enabled": ["m"]}},
        trees=[], path_trees={})
enabled({"plugins": {"enabled": ["m"], "disabled": ["mm"]}},
        trees=[], path_trees={"m": ["/pl/m", ["m", "mm"]]})
enabled({"plugins": {"enabled": ["m"]}},
        trees=[["/pl/m", ["m"]]], path_trees={"m": ["/pl/m", ["m"]]})
enabled({"plugins": {"enabled": ["m", "n"]}},
        trees=[["/pl/m", ["m"]]], path_trees={"n": ["/pl/n", ["n"]]})
# path_trees is not consulted without a plugins_dir (the live `if plugins_dir is not None`)
enabled({"plugins": {"enabled": ["m"]}}, path_trees={"m": ["/pl/m", ["m"]]})
enabled({"plugins": {"enabled": ["google_meet"]}},
        trees=[], path_trees={"google_meet": ["/pl/google-meet", ["google_meet", "google-meet"]]})
# a hit whose identity a later entry of plugins.disabled names is skipped, the
# next tree of the same entry still lands; an entry with no hit still falls back
enabled({"plugins": {"enabled": ["a", "b"], "disabled": ["f"]}},
        trees=[["/pl/one", ["a", "f"]], ["/pl/two", ["a"]]])
enabled({"plugins": {"enabled": ["m"], "disabled": ["off"]}},
        trees=[], path_trees={"m": ["/pl/m", ["m", "off"]]})
# names keep their raw spelling: "a " is a different (still non-blank) entry
enabled({"plugins": {"enabled": ["a", "a "]}},
        trees=[["/pl/a", ["a"]]])
# the inverse alias direction: the catalog name answers to its bundled key
enabled({"plugins": {"enabled": ["google-meet"], "disabled": ["google_meet"]}})
enabled({"plugins": {"enabled": ["langfuse", "observability/langfuse"], "disabled": []}})

# ── plugin_spellings (manifest read injected) ───────────────────────────────
spellings("a/b")
spellings("C:\\x\\plug", "ns/plug")
spellings("d", "d", "manifest-name")
spellings("x", "", "")
spellings("p/q", "a/b/c", "z")
spellings("solo", "same", "same")


def main():
    with open(OUT, "w", encoding="utf-8", newline="\n") as fh:
        for c in CASES:
            fh.write(json.dumps(c, ensure_ascii=False) + "\n")
    print(f"wrote {len(CASES)} cases -> {OUT}")


if __name__ == "__main__":
    main()
