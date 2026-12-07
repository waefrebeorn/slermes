"""twin for hermes_cli/plugins.py:_get_pre_tool_call_directive_details."""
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
    PY_FN = "_get_pre_tool_call_directive_details"
    C_FN = "_get_pre_tool_call_directive_details"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_cli.lifecycle")
        stub.invoke_hook = lambda name, **kw: list(fx.get("hook_results") or [])
        saved_lc = sys.modules.get("hermes_cli.lifecycle")
        try:
            sys.modules["hermes_cli.lifecycle"] = stub
            d = self._fn(fx.get("tool_name") or "mytool", fx.get("args") or {})
            return "%s|%s" % (d.action, d.message)
        finally:
            if saved_lc is None:
                sys.modules.pop("hermes_cli.lifecycle", None)
            else:
                sys.modules["hermes_cli.lifecycle"] = saved_lc

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
