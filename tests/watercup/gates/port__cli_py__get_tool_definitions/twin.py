"""twin for cli.py:get_tool_definitions."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "cli.py"
    PY_FN = "get_tool_definitions"
    C_FN = "get_tool_definitions"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        ms_stub = types.ModuleType("hermes_cli.mcp_startup")
        calls = []
        ms_stub.wait_for_mcp_discovery = lambda: calls.append(1)
        mt_stub = types.ModuleType("model_tools")
        mt_stub.get_tool_definitions = lambda *a, **kw: fx.get("tools") or ["t1"]
        saved_ms = sys.modules.get("hermes_cli.mcp_startup")
        saved_mt = sys.modules.get("model_tools")
        try:
            sys.modules["hermes_cli.mcp_startup"] = ms_stub
            sys.modules["model_tools"] = mt_stub
            r = self._fn()
            return ",".join(str(x) for x in r) if isinstance(r, list) else str(r)
        finally:
            if saved_ms is None:
                sys.modules.pop("hermes_cli.mcp_startup", None)
            else:
                sys.modules["hermes_cli.mcp_startup"] = saved_ms
            if saved_mt is None:
                sys.modules.pop("model_tools", None)
            else:
                sys.modules["model_tools"] = saved_mt

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
