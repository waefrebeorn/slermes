"""twin for hermes_cli/tools_config.py:_estimate_tool_tokens."""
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
    PY_FN = "_estimate_tool_tokens"
    C_FN = "_estimate_tool_tokens"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub_mt = types.ModuleType("model_tools")
        stub_reg = types.ModuleType("tools.registry")
        stub_reg.registry = types.SimpleNamespace(_generation=0)
        saved_mt = sys.modules.get("model_tools")
        saved_reg = sys.modules.get("tools.registry")
        try:
            sys.modules["model_tools"] = stub_mt
            sys.modules["tools.registry"] = stub_reg
            try:
                r = self._fn()
                return "count:%d" % len(r) if isinstance(r, dict) else str(r)
            except Exception as exc:
                return "exc:%s" % type(exc).__name__
        finally:
            if saved_mt is None:
                sys.modules.pop("model_tools", None)
            else:
                sys.modules["model_tools"] = saved_mt
            if saved_reg is None:
                sys.modules.pop("tools.registry", None)
            else:
                sys.modules["tools.registry"] = saved_reg

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
