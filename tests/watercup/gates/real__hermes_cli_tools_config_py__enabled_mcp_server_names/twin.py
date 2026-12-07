"""twin for hermes_cli/tools_config.py:enabled_mcp_server_names."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/tools_config.py"
    PY_FN = "enabled_mcp_server_names"
    C_FN = "enabled_mcp_server_names"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        stub_common = types.ModuleType("tools.mcp.common")
        stub_common.mcp_server_enabled = lambda cfg: True
        saved_common = sys.modules.get("tools.mcp.common")
        saved_proj = getattr(mod, "_projected_plugin_toolsets", None)
        try:
            sys.modules["tools.mcp.common"] = stub_common
            if saved_proj is not None:
                mod._projected_plugin_toolsets = lambda: []
            r = self._fn(fx.get("config") or {})
            return "count:%d" % len(r) if isinstance(r, (set, frozenset, list)) else str(r)
        finally:
            if saved_common is None:
                sys.modules.pop("tools.mcp.common", None)
            else:
                sys.modules["tools.mcp.common"] = saved_common
            if saved_proj is not None:
                mod._projected_plugin_toolsets = saved_proj

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
