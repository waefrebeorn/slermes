"""twin for hermes_cli/plugins.py:_discover_and_load_inner."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/plugins.py"
    PY_FN = "_discover_and_load_inner"
    C_FN = "_discover_and_load_inner"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_discover_and_load_inner" in vars(_v):
                owner_cls = _v
                break
        mod = self._mod
        obj = object.__new__(owner_cls)
        obj._collect_directory_manifests = lambda: []
        obj._scan_entry_points = lambda: []
        saved = {k: getattr(mod, k, None) for k in ("_get_disabled_plugins", "_get_enabled_plugins", "legacy_relay_plugin_keys", "resolve_manifest_winners", "resolve_plugin_load_order", "manifest_key")}
        try:
            if saved.get("_get_disabled_plugins") is not None:
                mod._get_disabled_plugins = lambda: set()
            if saved.get("_get_enabled_plugins") is not None:
                mod._get_enabled_plugins = lambda: None
            if saved.get("legacy_relay_plugin_keys") is not None:
                mod.legacy_relay_plugin_keys = lambda enabled: []
            if saved.get("resolve_manifest_winners") is not None:
                mod.resolve_manifest_winners = lambda manifests: {}
            obj._discover_and_load_inner()
            return "done"
        finally:
            for _k, _v in saved.items():
                if _v is not None:
                    setattr(mod, _k, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
