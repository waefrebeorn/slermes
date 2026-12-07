"""twin for hermes_cli/plugins.py:has_enabled_agent_plugin_mcp."""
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
    PY_FN = "has_enabled_agent_plugin_mcp"
    C_FN = "has_enabled_agent_plugin_mcp"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _FakeMgr:
            def has_enabled_portable_mcp(self, raw_config):
                return bool(fx.get("enabled"))
        saved_mgr = getattr(mod, "PluginManager", None)
        try:
            if saved_mgr is not None:
                mod.PluginManager = _FakeMgr
            return str(self._fn(fx.get("raw_config") or {}))
        finally:
            if saved_mgr is not None:
                mod.PluginManager = saved_mgr

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
