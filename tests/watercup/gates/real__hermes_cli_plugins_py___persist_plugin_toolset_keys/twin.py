"""twin for hermes_cli/plugins.py:_persist_plugin_toolset_keys."""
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
    PY_FN = "_persist_plugin_toolset_keys"
    C_FN = "_persist_plugin_toolset_keys"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        utils_stub = types.ModuleType("utils")
        written = []
        utils_stub.atomic_json_write = lambda path, data, indent=None, mode=None: written.append((str(path), data))
        saved_utils = sys.modules.get("utils")
        saved_ts = getattr(mod, "get_plugin_toolsets", None)
        saved_mgr = getattr(mod, "get_plugin_manager", None)
        saved_plat = getattr(mod, "get_plugin_toolset_default_platforms", None)
        saved_path = getattr(mod, "_plugin_toolset_keys_cache_path", None)
        try:
            sys.modules["utils"] = utils_stub
            if saved_ts is not None:
                mod.get_plugin_toolsets = lambda: [("tk1", "x", "telegram")]
            if saved_mgr is not None:
                mod.get_plugin_manager = lambda: types.SimpleNamespace(get_portable_mcp_servers=lambda: [])
            if saved_plat is not None:
                mod.get_plugin_toolset_default_platforms = lambda: {"tk1": ["telegram"]}
            if saved_path is not None:
                mod._plugin_toolset_keys_cache_path = lambda: Path("/cache/keys.json")
            self._fn()
            data = written[0][1] if written else {}
            return ",".join(data.get("toolset_keys") or [])
        finally:
            if saved_utils is None:
                sys.modules.pop("utils", None)
            else:
                sys.modules["utils"] = saved_utils
            if saved_ts is not None:
                mod.get_plugin_toolsets = saved_ts
            if saved_mgr is not None:
                mod.get_plugin_manager = saved_mgr
            if saved_plat is not None:
                mod.get_plugin_toolset_default_platforms = saved_plat
            if saved_path is not None:
                mod._plugin_toolset_keys_cache_path = saved_path

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
