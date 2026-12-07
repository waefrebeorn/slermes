"""twin for hermes_cli/plugins_cmd.py:_get_plugin_toolset_key."""
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/plugins_cmd.py"
    PY_FN = "_get_plugin_toolset_key"
    C_FN = "_get_plugin_toolset_key"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub_reg = types.ModuleType("tools.registry")
        stub_reg.registry = types.SimpleNamespace(get_entry=lambda name: None)
        stub_pl = types.ModuleType("hermes_cli.plugins")
        stub_pl.discover_plugins = lambda *a, **kw: []
        stub_pl.get_plugin_manager = lambda: types.SimpleNamespace(plugins={})
        saved_reg = sys.modules.get("tools.registry")
        saved_pl = sys.modules.get("hermes_cli.plugins")
        try:
            sys.modules["tools.registry"] = stub_reg
            sys.modules["hermes_cli.plugins"] = stub_pl
            r = self._fn(fx.get("name") or "nope")
            return "None" if r is None else str(r)
        finally:
            if saved_reg is None:
                sys.modules.pop("tools.registry", None)
            else:
                sys.modules["tools.registry"] = saved_reg
            if saved_pl is None:
                sys.modules.pop("hermes_cli.plugins", None)
            else:
                sys.modules["hermes_cli.plugins"] = saved_pl

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
