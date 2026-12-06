#!/usr/bin/env python3
"""Differential oracle for hermes_cli/plugins_settings.py (gate w15_pluginsset_b71c40)."""
import importlib.util
import json
import sys
import types

try:
    sys.stdin.reconfigure(encoding="utf-8", errors="replace")
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
except (ValueError, OSError):
    pass

QUARRY = os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent")
G = "w15_pluginsset_b71c40"
sys.path.insert(0, QUARRY)


def _mod(name, **attrs):
    m = types.ModuleType(name)
    for k, v in attrs.items():
        setattr(m, k, v)
    sys.modules[name] = m
    return m


# parent-package bootstrap + stub for the plugins_state import
_hc = _mod("hermes_cli")
_hc.__path__ = []
_mod("hermes_cli.plugins_state",
     _plugin_relative_segments=lambda key: [key],
     _plugin_settings_entry=lambda cfg, pid: {},
     save_plugin_setting=lambda pid, segs, value: None)

import os as _qos, sys as _qsys
_qsys.path.insert(0, _qos.path.dirname(_qos.path.abspath(__file__)))
from quarry_paths import quarry_src as _quarry_src
SRC = _quarry_src("/hermes_cli/plugins_settings.py")
_spec = importlib.util.spec_from_file_location("plugins_settings_live", SRC)
live = importlib.util.module_from_spec(_spec)
sys.modules["plugins_settings_live"] = live
_spec.loader.exec_module(live)

# injected seams: schema from the fixture, writer is a no-op.
#
# hermes_cli/plugins_settings is a PACKAGE now (__init__ re-exports from .fields), so the functions this area drives are
# defined in fields.py and their __globals__ is THAT dict -- patching attributes on the loaded __init__ module changed
# nothing, the real _manifest_config_schema read the plugin dir, and save_plugin_settings answered
# "ValueError: 'a' is not declared in the plugin's config_schema" on the case whose schema the fixture supplies.
FG = live.save_plugin_settings.__globals__ if hasattr(live, "save_plugin_settings") else live.__dict__
FG["_manifest_config_schema"] = lambda plugin_dir: {}
FG["save_plugin_setting"] = lambda pid, segs, value: None
FG["_plugin_relative_segments"] = lambda key: [key]
live._manifest_config_schema = FG["_manifest_config_schema"]
# _field_type is a PRIVATE helper of fields.py and the package __init__ does not re-export it either, so the 9
# field_type cases died with "module 'plugins_settings_live' has no attribute '_field_type'". Same fix as the seams above:
# take it from the defining module's own namespace, through whichever public function that module defines.
live._field_type = FG["_field_type"]
live.save_plugin_setting = FG["save_plugin_setting"]
live._plugin_relative_segments = FG["_plugin_relative_segments"]


def live_out(rec):
    func = rec.get("func")
    if func == "secret_env_name":
        return live.secret_env_name(rec.get("plugin_id", ""), rec.get("key", ""), rec.get("spec") or {})
    if func == "field_type":
        return live._field_type(rec.get("spec") or {})
    if func == "save_plugin_settings":
        FG["_manifest_config_schema"] = lambda plugin_dir: rec.get("schema") or {}
        return live.save_plugin_settings(rec.get("plugin_id", ""), None, rec.get("values") or {})
    return None


def main():
    cases = mism = 0
    for line in sys.stdin:
        line = line.strip()
        if not line or "{" not in line:
            continue
        try:
            rec = json.loads(line)
        except ValueError:
            continue
        if rec.get("func") not in ("secret_env_name", "field_type", "save_plugin_settings"):
            continue
        cases += 1
        try:
            py = live_out(rec)
        except ValueError as exc:
            py = f"ValueError: {exc}"
        except Exception as exc:
            print(f"LIVE ERROR {rec.get('func')}: {exc!r}", file=sys.stderr)
            mism += 1
            continue
        got = rec.get("out")
        if py != got:
            mism += 1
            print(f"MISMATCH {G} case={rec.get('case')} C={got!r} PY={py!r}", file=sys.stderr)
    if cases == 0:
        print(f"ORACLE {G}: 0 cases (link failure in disguise)")
        return 1
    print(f"ORACLE {G}: {cases} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
