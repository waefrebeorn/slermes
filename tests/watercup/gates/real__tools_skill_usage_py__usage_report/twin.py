"""twin for tools/skill_usage.py:usage_report."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/skill_usage.py"
    PY_FN = "usage_report"
    C_FN = "usage_report"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile as _tf
        td = Path(_tf.mkdtemp()) / "missing"
        plug_stub = types.ModuleType("hermes_cli.plugins")
        plug_stub.discover_plugins = lambda: None
        plug_stub.get_plugin_manager = lambda: types.SimpleNamespace(list_plugin_skill_metadata=lambda: [])
        saved_load = getattr(mod, "load_usage", None)
        saved_sd = getattr(mod, "_skills_dir", None)
        saved_plug = sys.modules.get("hermes_cli.plugins")
        try:
            sys.modules["hermes_cli.plugins"] = plug_stub
            if saved_load is not None:
                mod.load_usage = lambda: {}
            if saved_sd is not None:
                mod._skills_dir = lambda: td
            return "count:%d" % len(self._fn())
        finally:
            if saved_load is not None:
                mod.load_usage = saved_load
            if saved_sd is not None:
                mod._skills_dir = saved_sd
            if saved_plug is None:
                sys.modules.pop("hermes_cli.plugins", None)
            else:
                sys.modules["hermes_cli.plugins"] = saved_plug

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
