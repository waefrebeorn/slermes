"""twin for hermes_cli/plugins.py:_clear_plugin_submodules."""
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
    PY_FN = "_clear_plugin_submodules"
    C_FN = "_clear_plugin_submodules"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        calls = []
        saved_evict = getattr(mod, "_evict_modules", None)
        loaded_mod = types.ModuleType(fx.get("module_name") or "hermes_plugins.user.foo")
        loaded = types.SimpleNamespace(module=loaded_mod)
        manager = types.SimpleNamespace(_plugins={"p1": loaded}, scope_key="scope1")
        saved_scope = dict(getattr(mod, "_BARE_MODULE_SCOPE", {}) or {})
        try:
            if saved_evict is not None:
                mod._evict_modules = lambda name: calls.append(name)
            self._fn(manager if fx.get("has_manager") else None)
            return ",".join(calls) if calls else "noop"
        finally:
            if saved_evict is not None:
                mod._evict_modules = saved_evict
            if hasattr(mod, "_BARE_MODULE_SCOPE"):
                mod._BARE_MODULE_SCOPE.clear()
                mod._BARE_MODULE_SCOPE.update(saved_scope)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
